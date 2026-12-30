#ifndef DTENGINE_GUILAYOUT_H
#define DTENGINE_GUILAYOUT_H

//
// Automatic layout over GUI: the same elements, without rects. Each call
// takes the next place in the current group, which stacks its items top to
// bottom (vertical) or left to right (horizontal), GetSkin().layoutSpacing
// pixels apart. Only valid inside Component::OnGUI(), like GUI.
//     GUILayout::BeginArea({ 20, 20, 200, 300 });
//     GUILayout::Label("Menu");
//     GUILayout::Button("Jogar", [&] { ... });
//     GUILayout::BeginHorizontal();
//     GUILayout::Button("Config", [&] { ... });
//     GUILayout::Button("Sair", [&] { ... }, { .width = 80 });
//     GUILayout::EndHorizontal();
//     GUILayout::EndArea();
// Sizes: in a vertical group an item is as wide as the group (the area's
// width, at the top) and as tall as its content; in a horizontal group it
// has its content's size. GUILayoutOptions overrides either, in pixels or
// in percent of the group. The content size is CalcSize of the text (a
// Toggle adds its box; a Slider is 20 px tall and at least 120 px wide).
// Without BeginArea the layout starts at the top-left corner of the current
// GUI group, or of the window. Each GUI::BeginGroup is a layout of its own:
// GUILayout items inside it start at the group's corner, and after its
// EndGroup the enclosing layout goes on where it was.
// Every Begin needs its End in the same OnGUI (and inside the same group);
// whatever is left open is reported and closed when the OnGUI returns
//

#include <DTEngine/GUI.hpp>
#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>

#include <concepts>
#include <string_view>
#include <utility>

namespace DTEngine
{

// Per-call options, always the last argument, with designated initializers:
//     GUILayout::Button("OK", [&] { ... }, { .width = 120 });
//     GUILayout::Button("Metade", [&] { ... }, { .width = 50_pct });     // DTEngine::GUILiterals
//     GUILayout::Button("Vida: " + std::to_string(hp), [&] { ... }, { .id = "vida" });
struct GUILayoutOptions
{
    // Pixels, or percent of the current layout group's width or height (the
    // area's, at the top; a horizontal row inside a vertical group has the
    // group's width). A percentage in a group without that size (a vertical
    // group inside a horizontal one, without a width) is automatic, with a
    // one-time warning. Default: automatic (the sizes described above)
    GUILength width;
    GUILength height;

    // Explicit ID, as the id of the GUI overloads; empty = the text
    // (ignored by Begin* and Label)
    std::string_view id;
};

class GUILayout final
{
public:
    //
    // Groups
    //

    // A vertical layout inside rect (local to the current GUI group): items
    // start at its top-left corner, are clipped to it and stretch to its
    // width. Placed only by rect: doesn't take a place in the enclosing layout
    static void BeginArea(const Rect& rect);

    // A vertical layout area sized by its contents: as big as they are (every
    // item at its natural size), placed so that its pivot point lands on
    // position. In a vertical group inside it, the items stretch to the
    // widest one. For panels and menus whose size you don't want to compute:
    //     GUILayout::BeginArea(menuPos, Anchor::LowerLeft);   // grows up and right
    //     GUILayout::BeginVertical(GUI::GetSkin().box);
    //     GUILayout::Label("Menu");
    //     GUILayout::Button("Fechar", [&] { open = false; });
    //     GUILayout::EndVertical();
    //     GUILayout::EndArea();
    // The size is measured from the previous frame: on the first frame the
    // area is drawn (or drawn again after a frame without it) it's invisible
    // and ignores the mouse while it's measured, and when its contents change
    // size it takes one frame to follow. Percentage widths inside it fall
    // back to automatic (they'd depend on the size they make up).
    // Unlike the other areas and groups it doesn't clip its contents (it
    // already fits them): GUI elements placed past its edges with
    // GUI::Anchored, e.g. a close button over a corner, show and work.
    // id is needed only when the number of these areas drawn in an OnGUI
    // changes between frames; without one, each is known by its order
    static void BeginArea(const Vector2& position, Anchor pivot, std::string_view id = {});

    static void EndArea();

    // Groups take the next place of the enclosing group as one item, as big
    // as what was placed inside them. options.width/height fix that size; a
    // width also makes the items of a vertical group stretch to it. A
    // vertical group inside a vertical one is as wide as it; inside a
    // horizontal one, as wide as its widest item
    static void BeginVertical(const GUILayoutOptions& options = {});
    static void EndVertical();
    static void BeginHorizontal(const GUILayoutOptions& options = {});
    static void EndHorizontal();

    // Same, with a background: the style's normal look (color, or normalSprite
    // 9-sliced by border) fills the group's rect, drawn behind its contents,
    // and its padding insets them on every side. options.width/height are
    // the outer size, padding included. The background blocks and catches
    // the mouse like a GUI::Image, except over its own widgets:
    //     GUILayout::BeginVertical(GUI::GetSkin().box);
    // Note: BeginVertical({}) is ambiguous between a style and options; use
    // BeginVertical() for neither
    static void BeginVertical(const GUIStyle& style, const GUILayoutOptions& options = {});
    static void BeginHorizontal(const GUIStyle& style, const GUILayoutOptions& options = {});

    //
    // Elements (see GUI for what each one does and its styles)
    //

    static void Label(std::string_view text, const GUILayoutOptions& options = {});
    static void Label(std::string_view text, const GUIStyle& style, const GUILayoutOptions& options = {});

    template <std::invocable OnClick>
    static void Button(std::string_view text, OnClick&& onClick, const GUILayoutOptions& options = {})
    {
        Rect rect;
        if (ButtonRect(text, nullptr, options, rect))
            GUI::Button(rect, text, options.id, std::forward<OnClick>(onClick));
    }

    template <std::invocable OnClick>
    static void Button(std::string_view text, const GUIStyle& style, OnClick&& onClick,
                       const GUILayoutOptions& options = {})
    {
        Rect rect;
        if (ButtonRect(text, &style, options, rect))
            GUI::Button(rect, text, options.id, style, std::forward<OnClick>(onClick));
    }

    static bool Toggle(bool value, std::string_view text, const GUILayoutOptions& options = {});
    static bool Toggle(bool value, std::string_view text, const GUIStyle& style,
                       const GUILayoutOptions& options = {});
    static bool Toggle(bool value, std::string_view text, const GUIStyle& style, const GUIStyle& checkStyle,
                       const GUILayoutOptions& options = {});

    static float HorizontalSlider(float value, float min, float max, const GUILayoutOptions& options = {});
    static float HorizontalSlider(float value, float min, float max, const GUIStyle& slider,
                                  const GUIStyle& thumb, const GUILayoutOptions& options = {});

    // Natural size: 120 x 20 px, like a slider (stretched in vertical groups)
    static void ProgressBar(float value, float min, float max, const GUILayoutOptions& options = {});
    static void ProgressBar(float value, float min, float max, const GUIStyle& track, const GUIStyle& fill,
                            const GUILayoutOptions& options = {});

    // Empty space of pixels along the current group's axis
    static void Space(float pixels);

private:
    // Places a button (style null = the skin's) and writes its rect; false
    // outside OnGUI, where the button must not be drawn
    static bool ButtonRect(std::string_view text, const GUIStyle* style, const GUILayoutOptions& options,
                           Rect& rect);

    ~GUILayout() = default;
    GUILayout() = default;
};

}

#endif
