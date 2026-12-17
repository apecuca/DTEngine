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
