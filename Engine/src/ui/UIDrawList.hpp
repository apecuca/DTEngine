#ifndef DTENGINE_UIDRAWLIST_H
#define DTENGINE_UIDRAWLIST_H

#include <DTEngine/Utils.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace DTEngine
{

// One vertex of the UI mesh, in window pixels (top-left origin, Y down)
struct UIVertex
{
    float x, y;
    float u, v;
    std::uint32_t color;    // RGBA8, R in the lowest byte
};

// A run of indices drawn with one texture and one clip rect
struct UIDrawCmd
{
    unsigned int texId;     // 0 = the renderer's white texture (solid fills)
    Rect clipRect;
    std::uint32_t indexOffset;
    std::uint32_t indexCount;
};

// Geometry of one frame of immediate-mode GUI. Filled during OnGUI,
// drawn by the UIRenderer, cleared at the next frame.
// Consecutive quads with the same texture and clip merge into one command,
// so a typical HUD costs a handful of draw calls
class UIDrawList
{
public:
    // Empties everything; the base clip rect covers the whole window
    void Reset(const Rect& windowRect);

    void AddRectFilled(const Rect& rect, const Vector4& color);

    // uvTopLeft/uvBottomRight are the texture coordinates at the rect's
    // top-left and bottom-right corners
    void AddImage(unsigned int texId, const Rect& rect,
                  const Vector2& uvTopLeft, const Vector2& uvBottomRight, const Vector4& color);

    // Clip rects nest: each new one is intersected with the current one
    void PushClipRect(const Rect& rect);
    void PopClipRect();

    // Area where drawing (and hit-testing) is visible right now
    const Rect& GetCurrentClip() const { return clipStack.back(); }

    bool IsEmpty() const { return indices.empty(); }

    const std::vector<UIVertex>& GetVertices() const { return vertices; }
    const std::vector<std::uint32_t>& GetIndices() const { return indices; }
    const std::vector<UIDrawCmd>& GetCommands() const { return commands; }

public:
    static std::uint32_t PackColor(const Vector4& color);

private:
    void AddQuad(unsigned int texId, const Rect& rect,
                 const Vector2& uvTopLeft, const Vector2& uvBottomRight, const Vector4& color);

private:
    std::vector<UIVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<UIDrawCmd> commands;

    // Never empty after Reset: the base entry is the whole window
    std::vector<Rect> clipStack;
};

}

#endif
