#include <DTEngine/GUI.hpp>

#include "system/SystemRegistry.hpp"
#include "system/UISystem.hpp"

#include <algorithm>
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

void GUI::Image(const Rect& rect, int spriteIndex, const Vector4& tint)
{
    if (UISystem* ui = GetUIForCall("GUI::Image"))
        ui->Image(rect, spriteIndex, tint);
}

void GUI::Image(const Rect& rect, const Vector4& tint)
{
    if (UISystem* ui = GetUIForCall("GUI::Image"))
        ui->Image(rect, UISystem::DEFAULT_SPRITE, tint);
}

void GUI::Label(const Rect& rect, std::string_view text)
{
    if (UISystem* ui = GetUIForCall("GUI::Label"))
        ui->Label(rect, text, ui->GetSkin().label);
}

void GUI::Label(const Rect& rect, std::string_view text, const GUIStyle& style)
{
    if (UISystem* ui = GetUIForCall("GUI::Label"))
        ui->Label(rect, text, style);
}

//
// WIDGETS
//

bool GUI::ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id)
{
    if (UISystem* ui = GetUIForCall("GUI::Button"))
        return ui->ButtonBehavior(rect, text, id, ui->GetSkin().button);
    return false;
}

bool GUI::ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id,
                         const GUIStyle& style)
{
    if (UISystem* ui = GetUIForCall("GUI::Button"))
        return ui->ButtonBehavior(rect, text, id, style);
    return false;
}

bool GUI::Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id)
{
    if (UISystem* ui = GetUIForCall("GUI::Toggle")) {
        GUISkin& skin = ui->GetSkin();
        return ui->Toggle(rect, value, text, id, skin.toggle, skin.toggleCheck);
    }
    return value;
}

bool GUI::Toggle(const Rect& rect, bool value, std::string_view text, const GUIStyle& style)
{
    return Toggle(rect, value, text, std::string_view{}, style);
}

bool GUI::Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id,
                 const GUIStyle& style)
{
    if (UISystem* ui = GetUIForCall("GUI::Toggle"))
        return ui->Toggle(rect, value, text, id, style, ui->GetSkin().toggleCheck);
    return value;
}

bool GUI::Toggle(const Rect& rect, bool value, std::string_view text,
                 const GUIStyle& style, const GUIStyle& checkStyle)
{
    return Toggle(rect, value, text, std::string_view{}, style, checkStyle);
}

bool GUI::Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id,
                 const GUIStyle& style, const GUIStyle& checkStyle)
{
    if (UISystem* ui = GetUIForCall("GUI::Toggle"))
        return ui->Toggle(rect, value, text, id, style, checkStyle);
    return value;
}

float GUI::HorizontalSlider(const Rect& rect, float value, float min, float max, std::string_view id)
{
    if (UISystem* ui = GetUIForCall("GUI::HorizontalSlider")) {
        GUISkin& skin = ui->GetSkin();
        return ui->HorizontalSlider(rect, value, min, max, id, skin.slider, skin.sliderThumb);
    }
    return value;
}

float GUI::HorizontalSlider(const Rect& rect, float value, float min, float max,
                            const GUIStyle& slider, const GUIStyle& thumb)
{
    return HorizontalSlider(rect, value, min, max, std::string_view{}, slider, thumb);
}

float GUI::HorizontalSlider(const Rect& rect, float value, float min, float max,
                            std::string_view id, const GUIStyle& slider, const GUIStyle& thumb)
{
    if (UISystem* ui = GetUIForCall("GUI::HorizontalSlider"))
        return ui->HorizontalSlider(rect, value, min, max, id, slider, thumb);
    return value;
}

void GUI::ProgressBar(const Rect& rect, float value, float min, float max)
{
    if (UISystem* ui = GetUIForCall("GUI::ProgressBar")) {
        GUISkin& skin = ui->GetSkin();
        ui->ProgressBar(rect, value, min, max, skin.progressBar, skin.progressBarFill);
    }
}

void GUI::ProgressBar(const Rect& rect, float value, float min, float max,
                      const GUIStyle& track, const GUIStyle& fill)
{
    if (UISystem* ui = GetUIForCall("GUI::ProgressBar"))
        ui->ProgressBar(rect, value, min, max, track, fill);
}

//
// GROUPS
//

void GUI::BeginGroup(const Rect& rect)
{
    if (UISystem* ui = GetUIForCall("GUI::BeginGroup"))
        ui->BeginGroup(rect);
}

void GUI::EndGroup()
{
    if (UISystem* ui = GetUIForCall("GUI::EndGroup"))
        ui->EndGroup();
}

//
// RESPONSIVENESS
//

Vector2 GUI::GetScreenSize()
{
    // Not gated: meant to be read from Update too
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    return ui ? ui->GetScreenSize() : Vector2(0.0f, 0.0f);
}

Rect GUI::Anchored(Anchor anchor, GUILength width, GUILength height, const Vector2& offset)
{
    // Not gated: pure math over the current container (the window outside OnGUI)
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    Rect container = ui ? ui->GetContainer() : Rect {};

    return Anchored(container, anchor, width, height, offset);
}

Rect GUI::Anchored(const Rect& parent, Anchor anchor, GUILength width, GUILength height,
                   const Vector2& offset)
{
    // Automatic fills the container
    float w = std::max(0.0f, width.Resolve(parent.width, parent.width));
    float h = std::max(0.0f, height.Resolve(parent.height, parent.height));

    // Column and row of the anchor in its 3 x 3 grid: 0, 0.5 or 1 of the container
    int index = static_cast<int>(anchor);
    float hx = (float)(index % 3) * 0.5f;
    float vy = (float)(index / 3) * 0.5f;

    // The rect's own point (same factors) lands on the container's
    float anchorX = parent.x + parent.width * hx;
    float anchorY = parent.y + parent.height * vy;

    return Rect { anchorX - w * hx + offset.x, anchorY - h * vy + offset.y, w, h };
}

//
// STATE
//

void GUI::SetColor(const Vector4& color)
{
    // Reset for every OnGUI, so setting it anywhere else would do nothing
    if (UISystem* ui = GetUIForCall("GUI::SetColor"))
        ui->SetColor(color);
}

Vector4 GUI::GetColor()
{
    // Not gated: outside OnGUI it reads the default
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    return ui ? ui->GetColor() : Vector4(1.0f, 1.0f, 1.0f, 1.0f);
}

void GUI::SetEnabled(bool enabled)
{
    if (UISystem* ui = GetUIForCall("GUI::SetEnabled"))
        ui->SetEnabled(enabled);
}

bool GUI::IsEnabled()
{
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    return ui ? ui->IsEnabled() : true;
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

bool GUI::IsItemHovered()
{
    if (UISystem* ui = GetUIForCall("GUI::IsItemHovered"))
        return ui->IsItemHovered();
    return false;
}

bool GUI::IsItemHovered(std::string_view id)
{
    if (UISystem* ui = GetUIForCall("GUI::IsItemHovered"))
        return ui->IsItemHovered(id);
    return false;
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
