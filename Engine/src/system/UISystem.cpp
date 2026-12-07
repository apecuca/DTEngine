#include "system/UISystem.hpp"

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>

#include <iostream>

using namespace DTEngine;

UISystem::~UISystem()
{
    //
}

UISystem::UISystem()
{
    //
}

bool UISystem::Init()
{
    return true;
}

void UISystem::BeginFrame()
{
    // Stacks never carry over frames, even if a frame was cut short
    context.TruncateIDStack(0);
    currentComponent = nullptr;
    scopeIDStackBase = 0;

    inGUIPhase = true;
}

void UISystem::EndFrame()
{
    inGUIPhase = false;
}

void UISystem::ResetState()
{
    context.Reset();
    currentComponent = nullptr;
    scopeIDStackBase = 0;
}

bool UISystem::CheckGUIPhase(const char* caller)
{
    if (inGUIPhase && currentComponent != nullptr)
        return true;

    if (warnedCallers.insert(caller).second) {
        std::cerr << "[GUI] " << caller << " called outside of OnGUI; "
                  << "GUI calls are only valid inside Component::OnGUI, ignoring\n";
    }

    return false;
}

void UISystem::PushID(std::string_view str)
{
    context.PushID(str);
}

void UISystem::PushID(int value)
{
    context.PushID(value);
}

void UISystem::PopID()
{
    // Popping below the component's own scope would leak IDs into the
    // next component's scope
    if (context.GetIDStackSize() <= scopeIDStackBase) {
        std::cerr << "[GUI] PopID without a matching PushID in OnGUI of '"
                  << GetCurrentScopeName() << "', ignoring\n";
        return;
    }

    context.PopID();
}

void UISystem::BeginComponentScope(const Component& component)
{
    currentComponent = &component;

    context.PushID(static_cast<int>(component.GetID()));
    scopeIDStackBase = context.GetIDStackSize();
}

void UISystem::EndComponentScope()
{
    std::size_t leftover = context.GetIDStackSize() - scopeIDStackBase;
    if (leftover > 0) {
        std::cerr << "[GUI] OnGUI of '" << GetCurrentScopeName() << "' left "
                  << leftover << " PushID without PopID, restoring\n";
    }

    // Also drops the component's own ID pushed in BeginComponentScope
    context.TruncateIDStack(scopeIDStackBase - 1);

    currentComponent = nullptr;
    scopeIDStackBase = 0;
}

std::string UISystem::GetCurrentScopeName() const
{
    if (currentComponent == nullptr)
        return "<none>";

    return currentComponent->gameObject.name;
}
