#ifndef DTENGINE_GUI_H
#define DTENGINE_GUI_H

//
// Immediate-mode GUI, in the spirit of Unity's legacy OnGUI and Dear ImGui.
// Only valid inside Component::OnGUI(); calls made anywhere else are
// ignored (with a one-time warning per function).
// Rects are in window pixels: origin at the top-left corner, Y down. Inside
// a BeginGroup they are relative to the group's top-left corner instead.
// Label and every widget have an overload taking the GUIStyle to use instead
// of the skin's; it always comes last (before a Button's onClick).
// Widgets draw their style's color per state, or its sprite per state when
// it has one (9-sliced by GUIStyle::border). With a sprite, a widget catches
// the mouse (hover, clicks, click-through) only on the opaque pixels of the
// sprite it's showing, like an Image; without one, in its whole rect
//

#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>

#include <concepts>
#include <string_view>
#include <utility>

namespace DTEngine
{

class GUI final
{
public:
    //
    // Elements, drawn in call order (later calls on top)
    //

    // Sprite (index from RenderingManager::LoadSprite) stretched over the
    // rect, multiplied by tint. Catches the mouse on the opaque pixels of its
    // texture (alpha > 0.5): widgets drawn before it and under those pixels
    // can't be clicked through it, while clicks on transparent pixels reach
    // the widgets under it, or the desktop. The tint's alpha doesn't count,
    // so an invisible image (tint alpha 0) still blocks in its shape
    static void Image(const Rect& rect, int spriteIndex,
                      const Vector4& tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    // Without a sprite: the engine's default sprite (index 0, a white square),
    // so a plain rect in the tint's color that blocks the mouse in the whole
    // rect. Like Unity's Image with no sprite. For a panel with text, draw a
    // Label over it:
    //     GUI::Image({ 20, 20, 200, 80 }, Vector4(0.1f, 0.1f, 0.12f, 0.85f));
    //     GUI::Label({ 20, 20, 200, 80 }, "Painel");
    static void Image(const Rect& rect, const Vector4& tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    // Text only, styled by GetSkin().label. Doesn't catch the mouse: clicks on
    // it reach whatever is under it. UTF-8; '\n' starts a new line
    static void Label(const Rect& rect, std::string_view text);
    static void Label(const Rect& rect, std::string_view text, const GUIStyle& style);

    //
    // Widgets
    //

    // Clickable button showing text, styled by GetSkin().button. onClick runs right here,
    // inside this call, on the frame a click completes (pressed and released
    // over the button), exactly where the body of an `if` would run:
    //     GUI::Button({ 20, 60, 120, 40 }, "Heal", [&] { hp += 10; });
    // Without an id, text is also the button's ID (see PushID)
    template <std::invocable OnClick>
    static void Button(const Rect& rect, std::string_view text, OnClick&& onClick)
    {
        // Not {}: it would be ambiguous between an id and a style
        Button(rect, text, std::string_view{}, std::forward<OnClick>(onClick));
    }

    // Same, with an explicit ID that replaces text as the identifier: for
    // equal texts in the same scope, or a text that changes between frames:
    //     GUI::Button(r, "HP: " + std::to_string(hp), "hp", [&] { ... });
    template <std::invocable OnClick>
    static void Button(const Rect& rect, std::string_view text, std::string_view id,
                       OnClick&& onClick)
    {
        if (ButtonBehavior(rect, text, id))
            std::forward<OnClick>(onClick)();
    }

    template <std::invocable OnClick>
    static void Button(const Rect& rect, std::string_view text, const GUIStyle& style,
                       OnClick&& onClick)
    {
        Button(rect, text, std::string_view{}, style, std::forward<OnClick>(onClick));
    }

    template <std::invocable OnClick>
    static void Button(const Rect& rect, std::string_view text, std::string_view id,
                       const GUIStyle& style, OnClick&& onClick)
    {
        if (ButtonBehavior(rect, text, id, style))
            std::forward<OnClick>(onClick)();
    }

    // Check box with text on its right, styled by GetSkin().toggle, and a check
    // mark styled by GetSkin().toggleCheck. Returns the new value: !value on
    // the frame a click completes, value otherwise
    //     muted = GUI::Toggle({ 20, 60, 160, 30 }, muted, "Mudo");
    // The whole rect is clickable, unless the box has a sprite: then only the
    // box's (and the check's) opaque pixels, and the text lets clicks through.
    // Identified like a Button (id, else text)
    static bool Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id = {});
    static bool Toggle(const Rect& rect, bool value, std::string_view text, const GUIStyle& style);
    static bool Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id,
                       const GUIStyle& style);
    static bool Toggle(const Rect& rect, bool value, std::string_view text,
                       const GUIStyle& style, const GUIStyle& checkStyle);
    static bool Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id,
                       const GUIStyle& style, const GUIStyle& checkStyle);

    // Track over the rect with a thumb, styled by GetSkin().slider and
    // GetSkin().sliderThumb. The thumb is square, or with a sprite as tall as
    // the rect and as wide as the sprite's aspect ratio gives. Returns the new
    // value, always within [min, max] (min > max makes an inverted slider):
    //     volume = GUI::HorizontalSlider({ 20, 100, 200, 20 }, volume, 0.0f, 1.0f);
    // Pressing the track jumps the thumb to the mouse; while dragged, the
    // value follows the mouse X even outside the rect.
    // Without an id the slider gets an automatic ID from its order among the
    // scope's widgets without text: pass an id if widgets before it are drawn
    // only on some frames, or to query it with IsItemHovered(id)
    static float HorizontalSlider(const Rect& rect, float value, float min, float max,
                                  std::string_view id = {});
    static float HorizontalSlider(const Rect& rect, float value, float min, float max,
                                  const GUIStyle& slider, const GUIStyle& thumb);
    static float HorizontalSlider(const Rect& rect, float value, float min, float max,
                                  std::string_view id, const GUIStyle& slider, const GUIStyle& thumb);

    // Track over the rect, styled by GetSkin().progressBar, with a fill
    // (GetSkin().progressBarFill) from its left edge as wide as
    // (value - min) / (max - min) of the fill area, clamped to [0, 1]
    // (min > max inverts it, like the slider). The track's padding insets the
    // fill area. For health bars and the like: not interactive (no ID, no
    // hover), but it blocks the widgets under it and catches the mouse like
    // one. No text: draw a Label over it
    //     GUI::ProgressBar(r, hp, 0.0f, maxHp);
    //     GUI::Label(r, std::to_string(hp) + " / " + std::to_string(maxHp), centered);
    static void ProgressBar(const Rect& rect, float value, float min, float max);
    static void ProgressBar(const Rect& rect, float value, float min, float max,
                            const GUIStyle& track, const GUIStyle& fill);

    //
    // Groups
    //

    // Elements between BeginGroup and EndGroup are placed relative to the
    // group's top-left corner and clipped to it: nothing outside the group
    // shows or catches the mouse. The group itself is invisible and
    // doesn't catch the mouse. Groups nest; every BeginGroup needs an
    // EndGroup in the same OnGUI
    static void BeginGroup(const Rect& rect);
    static void EndGroup();

    //
    // Responsiveness. Rects are still pixels: these compute them from the
    // window or group size every frame, so the UI follows a resize
    //

    // Size of the window in pixels. Valid anywhere (e.g. in Update)
    static Vector2 GetScreenSize();

    // Rect of width x height attached to the anchor point of the current
    // container: the window, or {0, 0, w, h} of the innermost group or
    // GUILayout area (local, like every rect inside it). Percentages are of
    // the container's width or height; an automatic length fills it. offset
    // moves the result in pixels (+x right, +y down: use negative values to
    // move away from the right or bottom edge):
    //     using namespace DTEngine::GUILiterals;
    //     GUI::Label(GUI::Anchored(Anchor::LowerRight, 200, 40, { -20, -20 }), "Pontos: 10");
    //     GUI::Image(GUI::Anchored(Anchor::MiddleLeft, 30_pct, 100_pct), panelColor);
    // Valid anywhere; outside OnGUI the container is the window
    static Rect Anchored(Anchor anchor, GUILength width, GUILength height, const Vector2& offset = {});

    // Same, inside an explicit container (in the same coordinates as the result)
    static Rect Anchored(const Rect& parent, Anchor anchor, GUILength width, GUILength height,
                         const Vector2& offset = {});

    //
    // State. Applies to the elements drawn after the call, and goes back to
    // the default at the start of every component's OnGUI
    //

    // Multiplies every color drawn (backgrounds, text, sprites). Default white
    static void SetColor(const Vector4& color);
    static Vector4 GetColor();

    // Disabled elements are drawn faded and widgets ignore the mouse (but
    // still block it, like an Image). Default true
    static void SetEnabled(bool enabled);
    static bool IsEnabled();

    //
    // Queries
    //

    // True when the mouse is over interactive UI (Image, Button...) as drawn in
    // the last GUI frame. Valid anywhere, e.g. in Update to ignore world
    // clicks that landed on the UI
    static bool IsPointerOverUI();

    // Size a rect needs to fit text drawn with style: the text's size plus
    // the style's padding on every side. Valid anywhere, e.g. to lay out
    // widgets before drawing them:
    //     Vector2 size = GUI::CalcSize("Play", GUI::GetSkin().button);
    static Vector2 CalcSize(std::string_view text, const GUIStyle& style);

    // True when the mouse is over the last interactive widget (Button, Toggle,
    // Slider) drawn so far in this OnGUI, and that widget is the topmost one
    // under it. Image and Label don't count. False before the first
    // widget, and while disabled:
    //     GUI::Button(r, "Heal", [&] { hp += 10; });
    //     if (GUI::IsItemHovered()) GUI::Label(tip, "Restores 10 HP");
    static bool IsItemHovered();

    // Same for the widget with this key: its explicit id, or its text when it
    // has none. Works before or after the widget is drawn, but only in the
    // same OnGUI and at the same PushID level as the widget (anywhere else it
    // computes another ID and returns false). Widgets with an automatic ID
    // can't be found this way
    static bool IsItemHovered(std::string_view id);

    //
    // IDs
    //

    // Scopes the IDs of the widgets that follow, e.g. to tell apart widgets
    // with the same label drawn in a loop. Each component's OnGUI is already
    // scoped by the engine; every PushID needs a PopID in the same OnGUI
    static void PushID(std::string_view str);
    static void PushID(int value);
    static void PopID();

    //
    // Style
    //

    // Styles shared by every GUI element. Can be edited anywhere (e.g. in
    // Start), changes apply from the next element drawn
    static GUISkin& GetSkin();

private:
    // Hit-test, state and drawing of Button; true on the frame a click
    // completes. An empty id falls back to text. Always false outside OnGUI
    static bool ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id);
    static bool ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id,
                               const GUIStyle& style);

    ~GUI() = default;
    GUI() = default;

};

}

#endif
