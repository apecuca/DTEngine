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

#include <string_view>

namespace DTEngine
{

class GUI final
{
public:
    //
    // Elements, drawn in call order (later calls on top)
    //

    // Filled background, colored by GetSkin().box
    static void Box(const Rect& rect);

    // Sprite (index from RenderingManager::LoadSprite) stretched over the
    // rect, multiplied by tint
    static void DrawSprite(const Rect& rect, int spriteIndex,
                           const Vector4& tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f));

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
    ~GUI() = default;
    GUI() = default;

};

}

#endif
