#include "ui/UIDrawList.hpp"

#include <algorithm>
#include <cmath>

using namespace DTEngine;

void UIDrawList::Reset(const Rect& windowRect)
{
    vertices.clear();
    indices.clear();
    commands.clear();

    clipStack.clear();
    clipStack.push_back(windowRect);
}

void UIDrawList::AddRectFilled(const Rect& rect, const Vector4& color)
{
    // Any UV works on the 1x1 white texture
    AddQuad(0, rect, Vector2(0.0f, 0.0f), Vector2(1.0f, 1.0f), color);
}

void UIDrawList::AddImage(unsigned int texId, const Rect& rect,
                          const Vector2& uvTopLeft, const Vector2& uvBottomRight, const Vector4& color)
{
    AddQuad(texId, rect, uvTopLeft, uvBottomRight, color);
}

void UIDrawList::PushClipRect(const Rect& rect)
{
    clipStack.push_back(GetCurrentClip().Intersect(rect));
}

void UIDrawList::PopClipRect()
{
    // The base (window) clip always stays
    if (clipStack.size() > 1)
        clipStack.pop_back();
}

std::uint32_t UIDrawList::PackColor(const Vector4& color)
{
    auto toByte = [](float channel) -> std::uint32_t {
        return static_cast<std::uint32_t>(std::lround(std::clamp(channel, 0.0f, 1.0f) * 255.0f));
    };

    return toByte(color.x) | (toByte(color.y) << 8) | (toByte(color.z) << 16) | (toByte(color.w) << 24);
}

void UIDrawList::AddQuad(unsigned int texId, const Rect& rect,
                         const Vector2& uvTopLeft, const Vector2& uvBottomRight, const Vector4& color)
{
    const Rect& clip = GetCurrentClip();

    // Fully clipped or degenerate quads cost nothing
    Rect visible = clip.Intersect(rect);
    if (visible.width <= 0.0f || visible.height <= 0.0f)
        return;

    // Extend the last command when nothing changed, otherwise start a new one
    std::uint32_t firstIndex = static_cast<std::uint32_t>(indices.size());
    if (commands.empty() || commands.back().texId != texId || commands.back().clipRect != clip)
        commands.push_back(UIDrawCmd{ texId, clip, firstIndex, 0 });

    std::uint32_t base = static_cast<std::uint32_t>(vertices.size());
    std::uint32_t packed = PackColor(color);

    float left = rect.x, right = rect.x + rect.width;
    float top = rect.y, bottom = rect.y + rect.height;

    vertices.push_back(UIVertex{ left,  top,    uvTopLeft.x,     uvTopLeft.y,     packed });
    vertices.push_back(UIVertex{ right, top,    uvBottomRight.x, uvTopLeft.y,     packed });
    vertices.push_back(UIVertex{ right, bottom, uvBottomRight.x, uvBottomRight.y, packed });
    vertices.push_back(UIVertex{ left,  bottom, uvTopLeft.x,     uvBottomRight.y, packed });

    // Two triangles: top-left, top-right, bottom-right / top-left, bottom-right, bottom-left
    for (std::uint32_t offset : { 0u, 1u, 2u, 0u, 2u, 3u })
        indices.push_back(base + offset);

    commands.back().indexCount += 6;
}
