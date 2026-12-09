#include "system/UISystem.hpp"

#include "ui/UIRenderer.hpp"
#include "system/SystemRegistry.hpp"
#include "system/RenderingSystem.hpp"

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/Sprite.hpp>
#include <DTEngine/Window.hpp>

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
    // Needs the GL context and the RenderingSystem, both up by now
    renderer = std::make_unique<UIRenderer>();

    return true;
}

void UISystem::BeginFrame()
{
    // Stacks never carry over frames, even if a frame was cut short
    context.TruncateIDStack(0);
    currentComponent = nullptr;
    scopeIDStackBase = 0;

    windowSize = Window::GetInstance()->GetSize();
    drawList.Reset(Rect{ 0.0f, 0.0f, windowSize.x, windowSize.y });

    inGUIPhase = true;
}

void UISystem::EndFrame()
{
    inGUIPhase = false;
}

void UISystem::Render()
{
    renderer->Render(drawList, windowSize);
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

    if (WarnOnce(caller)) {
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

//
// ELEMENTS
//

void UISystem::Box(const Rect& rect)
{
    drawList.AddRectFilled(rect, skin.box.normal);
}

void UISystem::DrawSprite(const Rect& rect, int spriteIndex, const Vector4& tint)
{
    RenderingSystem* rendering = SystemRegistry::GetSystem<RenderingSystem>();
    if (!rendering->IsValidSpriteIndex(spriteIndex)) {
        if (WarnOnce("GUI::DrawSprite:" + std::to_string(spriteIndex))) {
            std::cerr << "[GUI] DrawSprite: invalid sprite index " << spriteIndex
                      << " in OnGUI of '" << GetCurrentScopeName() << "', ignoring\n";
        }
        return;
    }

    const Sprite& sprite = rendering->GetSprite(spriteIndex);

    // stb_image loads images flipped (texture row 0 is the image's bottom),
    // so the top of the rect samples v = 1
    drawList.AddImage(sprite.texId, rect, Vector2(0.0f, 1.0f), Vector2(1.0f, 0.0f), tint);
}

//
// HELPERS
//

std::string UISystem::GetCurrentScopeName() const
{
    if (currentComponent == nullptr)
        return "<none>";

    return currentComponent->gameObject.name;
}

bool UISystem::WarnOnce(const std::string& key)
{
    return warnedKeys.insert(key).second;
}
