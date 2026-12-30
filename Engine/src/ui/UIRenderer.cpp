#include "ui/UIRenderer.hpp"

#include "ui/UIDrawList.hpp"
#include <DTEngine/Shader.hpp>
#include <DTEngine/Utils.hpp>
#include "system/SystemRegistry.hpp"
#include "system/RenderingSystem.hpp"

#include "glad/glad.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

using namespace DTEngine;

namespace
{

// glScissor works in framebuffer pixels with the origin at the bottom-left;
// UI rects are top-left, Y down. Rounded outwards so edges are never cut
void SetScissor(const Rect& rect, float windowHeight)
{
    int left   = (int)std::floor(rect.x);
    int right  = (int)std::ceil(rect.x + rect.width);
    int top    = (int)std::floor(rect.y);
    int bottom = (int)std::ceil(rect.y + rect.height);

    glScissor(left, (int)windowHeight - bottom, right - left, bottom - top);
}

}

UIRenderer::~UIRenderer()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteTextures(1, &whiteTexId);
}

UIRenderer::UIRenderer()
{
    RenderingSystem* rendering = SystemRegistry::GetSystem<RenderingSystem>();
    rendering->LoadInternalShader("shaders/ui.vert", "shaders/ui.frag", shader);
    rendering->LoadInternalShader("shaders/ui.vert", "shaders/ui_solid.frag", solidShader);

    // White texture
    const unsigned char white[4] = { 255, 255, 255, 255 };
    glGenTextures(1, &whiteTexId);
    glBindTexture(GL_TEXTURE_2D, whiteTexId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glBindTexture(GL_TEXTURE_2D, 0);

    // Dynamic mesh, refilled every frame
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // The EBO binding is stored in the VAO
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);

    // Position
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)offsetof(UIVertex, x));
    glEnableVertexAttribArray(0);
    // Texture coords
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)offsetof(UIVertex, u));
    glEnableVertexAttribArray(1);
    // Color: 4 bytes normalized to [0, 1]
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(UIVertex), (void*)offsetof(UIVertex, color));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void UIRenderer::Render(const UIDrawList& drawList, const Vector2& windowSize)
{
    Draw(drawList, windowSize, *shader);
}

void UIRenderer::Draw(const UIDrawList& drawList, const Vector2& windowSize, Shader& drawShader)
{
    if (drawList.IsEmpty())
        return;

    const auto& vertices = drawList.GetVertices();
    const auto& indices = drawList.GetIndices();

    // Pixels with the origin at the top-left, Y down (bottom = height, top = 0)
    drawShader.Bind();
    drawShader.SetMat3("projection", Matrix3::Ortho(0.0f, windowSize.x, windowSize.y, 0.0f));

    // Upload: glBufferData with new data also orphans last frame's storage
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(UIVertex), vertices.data(), GL_STREAM_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(std::uint32_t), indices.data(), GL_STREAM_DRAW);

    glEnable(GL_SCISSOR_TEST);
    glActiveTexture(GL_TEXTURE0);

    // Text (font distance fields) and everything else share the shader; the
    // uniform switches its mode, set only when it changes. Shaders without
    // it (the solid stamp) ignore it
    bool sdf = false;
    drawShader.SetInt("sdf", 0);

    for (const UIDrawCmd& cmd : drawList.GetCommands())
    {
        SetScissor(cmd.clipRect, windowSize.y);

        if (cmd.sdf != sdf) {
            sdf = cmd.sdf;
            drawShader.SetInt("sdf", sdf ? 1 : 0);
        }

        glBindTexture(GL_TEXTURE_2D, cmd.texId != 0 ? cmd.texId : whiteTexId);
        glDrawElements(GL_TRIANGLES, (GLsizei)cmd.indexCount, GL_UNSIGNED_INT,
                       (void*)(cmd.indexOffset * sizeof(std::uint32_t)));
    }

    // Leave the state as the world passes expect it
    glDisable(GL_SCISSOR_TEST);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    drawShader.Unbind();
}

void UIRenderer::StampSolid(const std::vector<Rect>& rects, const UIDrawList& sprites,
                            const Vector2& windowSize)
{
    // Rects: a scissored clear fills each one with no geometry or shader.
    // The clear color needs no restoring: every clear in the engine sets its own
    if (!rects.empty()) {
        glEnable(GL_SCISSOR_TEST);
        glClearColor(1.0f, 0.0f, 0.0f, 1.0f);

        for (const Rect& rect : rects) {
            SetScissor(rect, windowSize.y);
            glClear(GL_COLOR_BUFFER_BIT);
        }

        glDisable(GL_SCISSOR_TEST);
    }

    // Sprites: drawn with a shader that writes 1 on opaque pixels and
    // discards the rest. Everything here only ever writes 1, so the order
    // between rects and sprites doesn't matter
    Draw(sprites, windowSize, *solidShader);
}

std::vector<std::uint8_t> UIRenderer::ReadAlpha(unsigned int texId, int width, int height)
{
    if (width <= 0 || height <= 0)
        return {};

    const std::size_t texelCount = (std::size_t)width * (std::size_t)height;

    // RGBA rows are always 4-byte aligned, so the default GL_PACK_ALIGNMENT fits
    std::vector<std::uint8_t> rgba(texelCount * 4);
    glBindTexture(GL_TEXTURE_2D, texId);
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);

    std::vector<std::uint8_t> alpha(texelCount);
    for (std::size_t i = 0; i < texelCount; i++)
        alpha[i] = rgba[i * 4 + 3];

    return alpha;
}
