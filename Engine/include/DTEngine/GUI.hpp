#ifndef DTENGINE_GUI_H
#define DTENGINE_GUI_H

//
// Immediate-mode GUI, in the spirit of Unity's legacy OnGUI and Dear ImGui.
// Only valid inside Component::OnGUI(); calls made anywhere else are
// ignored (with a one-time warning per function)
//

#include <string_view>

namespace DTEngine
{

class GUI final
{
public:
    // Scopes the IDs of the widgets that follow, e.g. to tell apart widgets
    // with the same label drawn in a loop. Each component's OnGUI is already
    // scoped by the engine; every PushID needs a PopID in the same OnGUI
    static void PushID(std::string_view str);
    static void PushID(int value);
    static void PopID();

private:
    ~GUI() = default;
    GUI() = default;

};

}

#endif
