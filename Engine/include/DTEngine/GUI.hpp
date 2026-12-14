#ifndef DTENGINE_GUI_H
#define DTENGINE_GUI_H

//
// Immediate-mode GUI, in the spirit of Unity's legacy OnGUI and Dear ImGui.
// Only valid inside Component::OnGUI(); calls made anywhere else are
// ignored (with a one-time warning per function).
// Rects are in window pixels: origin at the top-left corner, Y down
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

    // Filled background, colored by GetSkin().box, with optional text placed
    // by the box style. Catches the mouse: widgets drawn before it and under
    // it can't be clicked through it
    static void Box(const Rect& rect, std::string_view text = {});

    // Text only, styled by GetSkin().label. Doesn't catch the mouse: clicks on
    // it reach whatever is under it. UTF-8; '\n' starts a new line
    static void Label(const Rect& rect, std::string_view text);

    // Sprite (index from RenderingManager::LoadSprite) stretched over the
    // rect, multiplied by tint. Catches the mouse like a Box, but only on the
    // opaque pixels of its texture (alpha > 0.5): clicks on transparent pixels
    // reach the widgets under it, or the desktop. The tint's alpha doesn't
    // count, so an invisible sprite (tint alpha 0) still blocks in its shape
    static void DrawSprite(const Rect& rect, int spriteIndex,
                           const Vector4& tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f));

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
        Button(rect, text, {}, std::forward<OnClick>(onClick));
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

    //
    // Queries
    //

    // True when the mouse is over interactive UI (Box, Button...) as drawn in
    // the last GUI frame. Valid anywhere, e.g. in Update to ignore world
    // clicks that landed on the UI
    static bool IsPointerOverUI();

    // Size a rect needs to fit text drawn with style: the text's size plus
    // the style's padding on every side. Valid anywhere, e.g. to lay out
    // widgets before drawing them:
    //     Vector2 size = GUI::CalcSize("Play", GUI::GetSkin().button);
    static Vector2 CalcSize(std::string_view text, const GUIStyle& style);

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

    ~GUI() = default;
    GUI() = default;

};

}

#endif
