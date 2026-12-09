#ifndef DTENGINE_UIRENDERER_H
#define DTENGINE_UIRENDERER_H

#include <memory>

namespace DTEngine
{

class Shader;
class UIDrawList;
struct Vector2;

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

private:
    unsigned int vao = 0, vbo = 0, ebo = 0;

    // 1x1 opaque white: lets solid fills share the textured shader
    unsigned int whiteTexId = 0;

    std::unique_ptr<Shader> shader;
};

}

#endif
