#ifndef DTENGINE_UIDRAWLIST_H
#define DTENGINE_UIDRAWLIST_H

#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace DTEngine
{

class Font;

// One vertex of the UI mesh, in window pixels (top-left origin, Y down)
struct UIVertex
{
    float x, y;
    float u, v;
    std::uint32_t color;    // RGBA8, R in the lowest byte
};

// A run of indices drawn with one texture, one clip rect and one shading mode
struct UIDrawCmd
{
    unsigned int texId;     // 0 = the renderer's white texture (solid fills)
    Rect clipRect;
    std::uint32_t indexOffset;
    std::uint32_t indexCount;
    bool sdf;               // texture is a font distance field (see Font), not colors
};

// Geometry of one frame of immediate-mode GUI. Filled during OnGUI,
// drawn by the UIRenderer, cleared at the next frame.
// Consecutive quads with the same texture, clip and shading merge into one command,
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

    // Whole texture (loaded flipped, like every sprite: v = 1 at the top)
    // over rect, 9-sliced by border (in texture pixels, texSize = texture
    // size). Corners keep their pixel size, shrunk in proportion when the
    // rect is smaller than two borders. A zero border is a single quad
    void AddImageSliced(unsigned int texId, const Rect& rect, const Vector2& texSize,
                        const GUIBorder& border, const Vector4& color);

    // UTF-8 text, size pixels tall, placed inside rect by anchor; '\n' starts
    // a new line, each line aligned on its own. Text larger than the rect
    // overflows it (only the current clip cuts it). Characters the font lacks
    // are skipped
    void AddText(const Font& font, float size, const Rect& rect, std::string_view text,
                 const Vector4& color, TextAnchor anchor);

    // Clip rects nest: each new one is intersected with the current one
    void PushClipRect(const Rect& rect);
    void PopClipRect();

    // A point in the draw order, between two commands
    struct Mark
    {
        std::size_t command;
        std::uint32_t index;
    };

    // The current end of the list. The next quad starts a new command, so a
    // mark always falls between commands (see MoveSinceMark)
    Mark GetMark();

    // Moves everything added since from back to to (an earlier mark), so it's
    // drawn before what was added between them. For a background known only
    // after its contents (GUILayout groups with a style). Vertices stay where
    // they are: only the indices and commands are reordered
    void MoveSinceMark(const Mark& from, const Mark& to);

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
                 const Vector2& uvTopLeft, const Vector2& uvBottomRight, const Vector4& color, bool sdf = false);

private:
    std::vector<UIVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<UIDrawCmd> commands;

    // Never empty after Reset: the base entry is the whole window
    std::vector<Rect> clipStack;

    // Set by GetMark: the next quad starts a new command instead of merging
    bool breakBatch = false;
};

}

#endif
