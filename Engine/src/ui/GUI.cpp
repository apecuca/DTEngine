#include <DTEngine/GUI.hpp>

#include "system/SystemRegistry.hpp"
#include "system/UISystem.hpp"

using namespace DTEngine;

namespace
{

// The UISystem, or null when the call must be ignored (outside OnGUI)
UISystem* GetUIForCall(const char* caller)
{
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    if (ui == nullptr || !ui->CheckGUIPhase(caller))
        return nullptr;

    return ui;
}

}

//
// ID STACK
//

void GUI::PushID(std::string_view str)
{
    if (UISystem* ui = GetUIForCall("GUI::PushID"))
        ui->PushID(str);
}

void GUI::PushID(int value)
{
    if (UISystem* ui = GetUIForCall("GUI::PushID"))
        ui->PushID(value);
}

void GUI::PopID()
{
    if (UISystem* ui = GetUIForCall("GUI::PopID"))
        ui->PopID();
}
