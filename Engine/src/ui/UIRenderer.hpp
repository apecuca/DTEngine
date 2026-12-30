#ifndef DTENGINE_UIRENDERER_H
#define DTENGINE_UIRENDERER_H

#include <cstdint>
#include <memory>
#include <vector>

namespace DTEngine
{

class Shader;
class UIDrawList;
struct Vector2;
struct Rect;

// Draws a UIDrawList on the currently bound framebuffer, in window pixels.
// Owns the GL objects of the UI pass; must be created and destroyed while
// the GL context is alive
class UIRenderer
{
public:
    ~UIRenderer();
    UIRenderer();

    UIRenderer(const UIRenderer&) = delete;
    UIRenderer& operator=(const UIRenderer&) = delete;

    void Render(const UIDrawList& drawList, const Vector2& windowSize);

    // Marks the rects and the opaque pixels of the sprites as solid on the
    // bound framebuffer (the solid FBO): the window then catches the mouse
    // over them instead of passing it through to the desktop
    void StampSolid(const std::vector<Rect>& rects, const UIDrawList& sprites,
                    const Vector2& windowSize);

    // Alpha of every texel of a texture (level 0), row 0 first. Textures
    // without alpha come back fully opaque
    static std::vector<std::uint8_t> ReadAlpha(unsigned int texId, int width, int height);

private:
    void Draw(const UIDrawList& drawList, const Vector2& windowSize, Shader& drawShader);

private:
    unsigned int vao = 0, vbo = 0, ebo = 0;

    // 1x1 opaque white: lets solid fills share the textured shader
    unsigned int whiteTexId = 0;

    std::unique_ptr<Shader> shader;

    // Writes 1 on the opaque pixels of sprites, discards the rest
    std::unique_ptr<Shader> solidShader;
};

}

#endif
