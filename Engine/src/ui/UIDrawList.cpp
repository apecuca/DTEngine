#include "ui/UIDrawList.hpp"

#include "ui/Font.hpp"
#include "ui/NineSlice.hpp"
#include "ui/Utf8.hpp"

#include <algorithm>
#include <cmath>

using namespace DTEngine;

namespace
{

// 0 = left/top, 0.5 = center, 1 = right/bottom
float HorizontalFactor(TextAnchor anchor)
{
    switch (anchor) {
        case TextAnchor::UpperCenter: case TextAnchor::MiddleCenter: case TextAnchor::LowerCenter: return 0.5f;
        case TextAnchor::UpperRight:  case TextAnchor::MiddleRight:  case TextAnchor::LowerRight:  return 1.0f;
        default: return 0.0f;
    }
}

float VerticalFactor(TextAnchor anchor)
{
    switch (anchor) {
        case TextAnchor::MiddleLeft: case TextAnchor::MiddleCenter: case TextAnchor::MiddleRight: return 0.5f;
        case TextAnchor::LowerLeft:  case TextAnchor::LowerCenter:  case TextAnchor::LowerRight:  return 1.0f;
        default: return 0.0f;
    }
}

}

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

void UIDrawList::AddImageSliced(unsigned int texId, const Rect& rect, const Vector2& texSize,
                                const GUIBorder& border, const Vector4& color)
{
    // Same grid as the hit-test of widget sprites (see NineSlice.hpp)
    SliceGrid grid;
    if (!ComputeSliceGrid(rect, texSize, border, grid))
        return;

    // Zero-sized slices (zero borders) are dropped by AddQuad
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            Rect slice { grid.xs[col], grid.ys[row], grid.xs[col + 1] - grid.xs[col], grid.ys[row + 1] - grid.ys[row] };
            AddQuad(texId, slice, Vector2(grid.us[col], grid.vs[row]), Vector2(grid.us[col + 1], grid.vs[row + 1]), color);
        }
    }
}

void UIDrawList::AddText(const Font& font, const Rect& rect, std::string_view text,
                         const Vector4& color, TextAnchor anchor)
{
    if (text.empty())
        return;

    const float hFactor = HorizontalFactor(anchor);
    const float vFactor = VerticalFactor(anchor);

    // The block is placed by its full height, then each line by its own width
    const float blockHeight = font.CalcTextSize(text).y;
    const float blockTop = rect.y + (rect.height - blockHeight) * vFactor;

    std::size_t start = 0;
    int lineIndex = 0;
    while (true) {
        std::size_t end = text.find('\n', start);
        std::string_view line = text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);

        // Line start and baseline on whole pixels keep the text sharp
        float penX = std::round(rect.x + (rect.width - font.MeasureLine(line)) * hFactor);
        float baselineY = std::round(blockTop + font.GetAscent() + lineIndex * font.GetLineHeight());

        std::uint32_t previous = 0;
        std::size_t i = 0;
        std::uint32_t codepoint = 0;
        while (NextCodepoint(line, i, codepoint)) {
            // Kerning only between glyphs that exist, exactly like MeasureLine
            float pen = penX + (previous != 0 ? font.GetKerning(previous, codepoint) : 0.0f);

            Font::GlyphQuad quad;
            if (!font.BuildGlyphQuad(codepoint, pen, baselineY, quad))
                continue;   // no glyph (e.g. '\r'): skipped, the pen doesn't move

            // Spaces have an empty quad: AddQuad drops it, the pen still moved
            AddQuad(font.GetTexId(), quad.rect, quad.uvTopLeft, quad.uvBottomRight, color);
            penX = pen;
            previous = codepoint;
        }

        if (end == std::string_view::npos)
            break;
        start = end + 1;
        lineIndex++;
    }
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
