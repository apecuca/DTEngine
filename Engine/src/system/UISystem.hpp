#ifndef DTENGINE_UISYSTEM_H
#define DTENGINE_UISYSTEM_H

#include "system/InternalSystem.hpp"
#include "ui/GUIContext.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_set>

namespace DTEngine
{

class Component;

// Immediate-mode GUI. Each frame: BeginFrame, every enabled component's
// OnGUI (bracketed by Begin/EndComponentScope), EndFrame. Nothing built
// during a frame survives it, except the per-ID widget state in the context
class UISystem : public InternalSystem
{
friend class SystemRegistry;
friend class Engine;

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

protected:
    bool Init() override;

private:
    void BeginFrame();
    void EndFrame();

    // Name used in error messages for the component running OnGUI
    std::string GetCurrentScopeName() const;

private:
    GUIContext context;

    // True between BeginFrame and EndFrame
    bool inGUIPhase = false;

    // Component whose OnGUI is running; null between components
    const Component* currentComponent = nullptr;

    // ID stack height right after the current component's own ID was pushed.
    // PopID can't go below it
    std::size_t scopeIDStackBase = 0;

    // Callers already warned about GUI calls outside OnGUI
    std::unordered_set<std::string> warnedCallers;
};

}

#endif
