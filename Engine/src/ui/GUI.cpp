#include <DTEngine/GUI.hpp>

#include "system/SystemRegistry.hpp"
#include "system/UISystem.hpp"

#include <stdexcept>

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
// ELEMENTS
//

void GUI::Box(const Rect& rect, std::string_view text)
{
    if (UISystem* ui = GetUIForCall("GUI::Box"))
        ui->Box(rect, text);
}

void GUI::Label(const Rect& rect, std::string_view text)
{
    if (UISystem* ui = GetUIForCall("GUI::Label"))
        ui->Label(rect, text);
}

void GUI::DrawSprite(const Rect& rect, int spriteIndex, const Vector4& tint)
{
    if (UISystem* ui = GetUIForCall("GUI::DrawSprite"))
        ui->DrawSprite(rect, spriteIndex, tint);
}

//
// WIDGETS
//

bool GUI::ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id)
{
    if (UISystem* ui = GetUIForCall("GUI::Button"))
        return ui->ButtonBehavior(rect, text, id);
    return false;
}

//
// QUERIES
//

bool GUI::IsPointerOverUI()
{
    // Not gated by the OnGUI phase: meant to be read from Update too
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    return ui ? ui->IsPointerOverUI() : false;
}

Vector2 GUI::CalcSize(std::string_view text, const GUIStyle& style)
{
    // Not gated by the OnGUI phase: a pure measurement, useful for layout anywhere
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    return ui ? ui->CalcSize(text, style) : Vector2(0.0f, 0.0f);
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

//
// STYLE
//

GUISkin& GUI::GetSkin()
{
    // Not restricted to OnGUI: the skin is configuration, not drawing
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    if (ui == nullptr)
        throw std::runtime_error("GUI::GetSkin called while the engine is not running");

    return ui->GetSkin();
}
