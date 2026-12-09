#ifndef DTENGINE_UISYSTEM_H
#define DTENGINE_UISYSTEM_H

#include "system/InternalSystem.hpp"
#include "ui/GUIContext.hpp"
#include "ui/UIDrawList.hpp"

#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_set>

namespace DTEngine
{

class Component;
class UIRenderer;

// Immediate-mode GUI. Each frame: BeginFrame, every enabled component's
// OnGUI (bracketed by Begin/EndComponentScope), EndFrame, then Render from
// the RenderingSystem. Nothing built during a frame survives it, except the
// per-ID widget state in the context
class UISystem : public InternalSystem
{
friend class SystemRegistry;
friend class Engine;
friend class RenderingSystem;

public:
    ~UISystem();
    UISystem();

public:
    // True if GUI calls are allowed right now (inside an OnGUI). Otherwise
    // warns once per caller and returns false, so the call is ignored
    bool CheckGUIPhase(const char* caller);

    void PushID(std::string_view str);
    void PushID(int value);
    void PopID();

    // Brackets every Component::OnGUI call. Scopes the component's IDs
    // under its entity ID (two objects running the same script don't share
    // widget IDs) and repairs any stack the component left unbalanced
    void BeginComponentScope(const Component& component);
    void EndComponentScope();

    // Drops all cross-frame GUI state; called on world swap
    void ResetState();

    //
    // Elements
    //

    void Box(const Rect& rect);
    void DrawSprite(const Rect& rect, int spriteIndex, const Vector4& tint);

    GUISkin& GetSkin() { return skin; }

protected:
    bool Init() override;

private:
    void BeginFrame();
    void EndFrame();

    // Draws this frame's GUI on the bound framebuffer (the window), on top of everything
    void Render();

    // Name used in error messages for the component running OnGUI
    std::string GetCurrentScopeName() const;

    // True only the first time a key is seen, so repeated problems
    // (every frame) are logged once
    bool WarnOnce(const std::string& key);

private:
    GUIContext context;
    GUISkin skin;

    UIDrawList drawList;
    std::unique_ptr<UIRenderer> renderer;

    // Window size captured at BeginFrame, shared by building and drawing
    Vector2 windowSize;

    // True between BeginFrame and EndFrame
    bool inGUIPhase = false;

    // Component whose OnGUI is running; null between components
    const Component* currentComponent = nullptr;

    // ID stack height right after the current component's own ID was pushed.
    // PopID can't go below it
    std::size_t scopeIDStackBase = 0;

    // Problems already logged (see WarnOnce)
    std::unordered_set<std::string> warnedKeys;
};

}

#endif
