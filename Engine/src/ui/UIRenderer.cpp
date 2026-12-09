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

UIRenderer::~UIRenderer()
{
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &ebo);
    glDeleteTextures(1, &whiteTexId);
}

UIRenderer::UIRenderer()
{
    SystemRegistry::GetSystem<RenderingSystem>()->LoadInternalShader(
        "shaders/ui.vert", "shaders/ui.frag", shader);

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
    if (drawList.IsEmpty())
        return;

    const auto& vertices = drawList.GetVertices();
    const auto& indices = drawList.GetIndices();

    // Pixels with the origin at the top-left, Y down (bottom = height, top = 0)
    shader->Bind();
    shader->SetMat3("projection", Matrix3::Ortho(0.0f, windowSize.x, windowSize.y, 0.0f));

    // Upload: glBufferData with new data also orphans last frame's storage
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(UIVertex), vertices.data(), GL_STREAM_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(std::uint32_t), indices.data(), GL_STREAM_DRAW);

    glEnable(GL_SCISSOR_TEST);
    glActiveTexture(GL_TEXTURE0);

    for (const UIDrawCmd& cmd : drawList.GetCommands())
    {
        // Scissor is in framebuffer pixels with the origin at the bottom-left
        const Rect& clip = cmd.clipRect;
        int left   = (int)std::floor(clip.x);
        int right  = (int)std::ceil(clip.x + clip.width);
        int top    = (int)std::floor(clip.y);
        int bottom = (int)std::ceil(clip.y + clip.height);
        glScissor(left, (int)windowSize.y - bottom, right - left, bottom - top);

        glBindTexture(GL_TEXTURE_2D, cmd.texId != 0 ? cmd.texId : whiteTexId);
        glDrawElements(GL_TRIANGLES, (GLsizei)cmd.indexCount, GL_UNSIGNED_INT,
                       (void*)(cmd.indexOffset * sizeof(std::uint32_t)));
    }

    // Leave the state as the world passes expect it
    glDisable(GL_SCISSOR_TEST);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    shader->Unbind();
}
