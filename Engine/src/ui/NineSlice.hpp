#ifndef DTENGINE_NINESLICE_H
#define DTENGINE_NINESLICE_H

#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>

#include <algorithm>

namespace DTEngine
{

// Screen and texture coordinates of the 3 x 3 slices of a sprite drawn over
// a rect with 9-slice borders (GUIBorder). Shared by the drawing
// (UIDrawList::AddImageSliced) and the hit-test of its opaque pixels, so
// both map a point of the rect to the same texel. All-zero borders give the
// plain stretched mapping (the outer slices have zero size)
struct SliceGrid
{
    float xs[4], ys[4];     // screen edges of the slices
    float us[4], vs[4];     // texture coordinates at those edges
};

// False when the texture has no size (nothing can be drawn)
inline bool ComputeSliceGrid(const Rect& rect, const Vector2& texSize, const GUIBorder& border, SliceGrid& grid)
{
    if (texSize.x <= 0.0f || texSize.y <= 0.0f)
        return false;

    float left = std::max(0.0f, border.left);
    float right = std::max(0.0f, border.right);
    float top = std::max(0.0f, border.top);
    float bottom = std::max(0.0f, border.bottom);

    // Borders keep their pixel size on screen, unless two of them don't fit
    float screenLeft = left, screenRight = right;
    if (left + right > rect.width && left + right > 0.0f) {
        float scale = rect.width / (left + right);
        screenLeft *= scale;
        screenRight *= scale;
    }

    float screenTop = top, screenBottom = bottom;
    if (top + bottom > rect.height && top + bottom > 0.0f) {
        float scale = rect.height / (top + bottom);
        screenTop *= scale;
        screenBottom *= scale;
    }

    const float rectRight = rect.x + rect.width;
    const float rectBottom = rect.y + rect.height;

    grid.xs[0] = rect.x;    grid.xs[1] = rect.x + screenLeft;   grid.xs[2] = rectRight - screenRight;    grid.xs[3] = rectRight;
    grid.ys[0] = rect.y;    grid.ys[1] = rect.y + screenTop;    grid.ys[2] = rectBottom - screenBottom;  grid.ys[3] = rectBottom;

    // Texture row 0 is the image's bottom, so v runs from 1 (top) down to 0
    grid.us[0] = 0.0f;      grid.us[1] = left / texSize.x;          grid.us[2] = 1.0f - right / texSize.x;  grid.us[3] = 1.0f;
    grid.vs[0] = 1.0f;      grid.vs[1] = 1.0f - top / texSize.y;    grid.vs[2] = bottom / texSize.y;        grid.vs[3] = 0.0f;

    return true;
}

namespace NineSliceDetail
{
    // Texture coordinate under position along one axis: the slice that
    // contains it (skipping zero-sized ones), interpolated linearly
    inline float AxisCoord(const float edges[4], const float coords[4], float position)
    {
        int slice = 2;
        for (int i = 0; i < 3; i++) {
            if (edges[i + 1] > edges[i] && position < edges[i + 1]) {
                slice = i;
                break;
            }
        }

        float size = edges[slice + 1] - edges[slice];
        float t = size > 0.0f ? std::clamp((position - edges[slice]) / size, 0.0f, 1.0f) : 0.0f;
        return coords[slice] + t * (coords[slice + 1] - coords[slice]);
    }
}

// Texture coordinates (u, v) under a point of the rect the grid was computed for
inline Vector2 SliceUV(const SliceGrid& grid, const Vector2& point)
{
    return Vector2(NineSliceDetail::AxisCoord(grid.xs, grid.us, point.x),
                   NineSliceDetail::AxisCoord(grid.ys, grid.vs, point.y));
}

}

#endif
