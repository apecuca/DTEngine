#include <DTEngine/GUILayout.hpp>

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

// Every element takes its rect from the layout (local to the current group,
// like any rect passed to GUI) and draws through the same UISystem calls as GUI

//
// GROUPS
//

void GUILayout::BeginArea(const Rect& rect)
{
    if (UISystem* ui = GetUIForCall("GUILayout::BeginArea"))
        ui->LayoutBeginArea(rect);
}

void GUILayout::BeginArea(const Vector2& position, Anchor pivot, std::string_view id)
{
    if (UISystem* ui = GetUIForCall("GUILayout::BeginArea"))
        ui->LayoutBeginArea(position, pivot, id);
}

void GUILayout::EndArea()
{
    if (UISystem* ui = GetUIForCall("GUILayout::EndArea"))
        ui->LayoutEndArea();
}

void GUILayout::BeginVertical(const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::BeginVertical"))
        ui->LayoutBeginGroup(false, options.width, options.height);
}

void GUILayout::EndVertical()
{
    if (UISystem* ui = GetUIForCall("GUILayout::EndVertical"))
        ui->LayoutEndGroup(false);
}

void GUILayout::BeginHorizontal(const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::BeginHorizontal"))
        ui->LayoutBeginGroup(true, options.width, options.height);
}

void GUILayout::EndHorizontal()
{
    if (UISystem* ui = GetUIForCall("GUILayout::EndHorizontal"))
        ui->LayoutEndGroup(true);
}

void GUILayout::BeginVertical(const GUIStyle& style, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::BeginVertical"))
        ui->LayoutBeginGroup(false, options.width, options.height, &style);
}

void GUILayout::BeginHorizontal(const GUIStyle& style, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::BeginHorizontal"))
        ui->LayoutBeginGroup(true, options.width, options.height, &style);
}

//
// ELEMENTS
//

void GUILayout::Label(std::string_view text, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::Label"))
        Label(text, ui->GetSkin().label, options);
}

void GUILayout::Label(std::string_view text, const GUIStyle& style, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::Label")) {
        Rect rect = ui->LayoutNextRect(ui->CalcSize(text, style), options.width, options.height);
        ui->Label(rect, text, style);
    }
}

bool GUILayout::ButtonRect(std::string_view text, const GUIStyle* style, const GUILayoutOptions& options,
                           Rect& rect)
{
    UISystem* ui = GetUIForCall("GUILayout::Button");
    if (ui == nullptr)
        return false;

    const GUIStyle& buttonStyle = style ? *style : ui->GetSkin().button;
    rect = ui->LayoutNextRect(ui->CalcSize(text, buttonStyle), options.width, options.height);
    return true;
}

bool GUILayout::Toggle(bool value, std::string_view text, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::Toggle")) {
        GUISkin& skin = ui->GetSkin();
        return Toggle(value, text, skin.toggle, skin.toggleCheck, options);
    }
    return value;
}

bool GUILayout::Toggle(bool value, std::string_view text, const GUIStyle& style,
                       const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::Toggle"))
        return Toggle(value, text, style, ui->GetSkin().toggleCheck, options);
    return value;
}

bool GUILayout::Toggle(bool value, std::string_view text, const GUIStyle& style, const GUIStyle& checkStyle,
                       const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::Toggle")) {
        Rect rect = ui->LayoutNextRect(ui->CalcToggleSize(text, style), options.width, options.height);
        return ui->Toggle(rect, value, text, options.id, style, checkStyle);
    }
    return value;
}

float GUILayout::HorizontalSlider(float value, float min, float max, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::HorizontalSlider")) {
        GUISkin& skin = ui->GetSkin();
        return HorizontalSlider(value, min, max, skin.slider, skin.sliderThumb, options);
    }
    return value;
}

float GUILayout::HorizontalSlider(float value, float min, float max, const GUIStyle& slider,
                                  const GUIStyle& thumb, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::HorizontalSlider")) {
        Rect rect = ui->LayoutNextRect(ui->CalcSliderSize(thumb), options.width, options.height);
        return ui->HorizontalSlider(rect, value, min, max, options.id, slider, thumb);
    }
    return value;
}

void GUILayout::ProgressBar(float value, float min, float max, const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::ProgressBar")) {
        GUISkin& skin = ui->GetSkin();
        ProgressBar(value, min, max, skin.progressBar, skin.progressBarFill, options);
    }
}

void GUILayout::ProgressBar(float value, float min, float max, const GUIStyle& track, const GUIStyle& fill,
                            const GUILayoutOptions& options)
{
    if (UISystem* ui = GetUIForCall("GUILayout::ProgressBar")) {
        Rect rect = ui->LayoutNextRect(ui->CalcProgressBarSize(), options.width, options.height);
        ui->ProgressBar(rect, value, min, max, track, fill);
    }
}

void GUILayout::Space(float pixels)
{
    if (UISystem* ui = GetUIForCall("GUILayout::Space"))
        ui->LayoutSpace(pixels);
}
