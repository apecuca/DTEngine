#ifndef DTENGINE_UISYSTEM_H
#define DTENGINE_UISYSTEM_H

#include "system/InternalSystem.hpp"
#include "ui/GUIContext.hpp"
#include "ui/UIDrawList.hpp"

#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace DTEngine
{

class Component;
class Font;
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

    void Box(const Rect& rect, std::string_view text);

    // Text only: no background, not solid, doesn't block hover
    void Label(const Rect& rect, std::string_view text);

    // Also catches the mouse, but only on the opaque pixels of its texture
    // (texel alpha > SOLID_ALPHA_THRESHOLD); the tint's alpha doesn't count
    void DrawSprite(const Rect& rect, int spriteIndex, const Vector4& tint);

    // Draws the button and returns true on the frame a click completes
    // (pressed and released over it). An empty id falls back to text
    bool ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id);

    GUISkin& GetSkin() { return skin; }

    // Mouse over any interactive UI rect of the last GUI frame
    bool IsPointerOverUI() const;

    // Text size plus the style's padding on every side
    Vector2 CalcSize(std::string_view text, const GUIStyle& style);

protected:
    bool Init() override;

private:
    void BeginFrame();
    void EndFrame();

    // Draws this frame's GUI on the bound framebuffer (the window), on top of everything
    void Render();

    // Stamps this frame's interactive rects on the bound framebuffer (the solid FBO)
    void RenderSolid();

    // ID of a widget: explicitId if given, otherwise its text. Warns once
    // when two widgets of the same scope end up with the same ID
    GUIID ResolveID(std::string_view text, std::string_view explicitId);

    // Mouse inside the rect and inside the current clip
    bool IsMouseOver(const Rect& rect) const;

    // Makes the window catch the mouse over the rect (clipped)
    void AddSolidRect(const Rect& rect);

    // Draws text inside the rect shrunk by the style's padding, placed by the
    // style's alignment, in its font and text color
    void DrawStyledText(const Rect& rect, std::string_view text, const GUIStyle& style);

    // The style's font, or the default font (0) when its index is invalid
    // (warned once per index)
    const Font& ResolveFont(int fontIndex);

    // A sprite drawn this frame, kept for hit-testing its opaque pixels
    struct SolidSprite
    {
        int spriteIndex;
        Rect rect;
        Rect clip;
    };

    // Alpha of every texel of a sprite (row 0 = the image's bottom), for
    // pixel-exact hit-testing on the CPU
    struct AlphaMask
    {
        int width = 0, height = 0;
        std::vector<std::uint8_t> alpha;
    };

    // The sprite's mask, read from its texture the first time it's needed
    const AlphaMask& GetAlphaMask(int spriteIndex);

    // Whether point falls on an opaque pixel of the sprite drawn over rect.
    // Uses the same texel and rule as the ui_solid.frag stamp
    bool IsSpriteOpaqueAt(int spriteIndex, const Rect& rect, const Vector2& point) const;

    // Point inside the sprite's clip and rect, and on one of its opaque pixels
    bool IsOverSolidSprite(const SolidSprite& sprite, const Vector2& point) const;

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

    // Left mouse button, read once at BeginFrame so every widget sees the same input
    struct MouseState
    {
        Vector2 position;
        bool down = false;      // pressed this frame
        bool up = false;        // released this frame
    };
    MouseState mouse;

    // Interactive rects of this frame (stamped on the solid FBO) and of the
    // last one (for IsPointerOverUI, which runs before this frame's OnGUI)
    std::vector<Rect> solidRects;
    std::vector<Rect> lastFrameSolidRects;

    // Same for sprites, which are solid only on their opaque pixels
    std::vector<SolidSprite> solidSprites;
    std::vector<SolidSprite> lastFrameSolidSprites;

    // This frame's sprites again, stamped on the solid FBO by ui_solid.frag
    UIDrawList solidSpriteList;

    // By sprite index. Never dropped: loaded sprites are never unloaded
    std::unordered_map<int, AlphaMask> alphaMasks;

    // Must match ui_solid.frag. Above half opacity, so soft edges don't block
    static constexpr float SOLID_ALPHA_THRESHOLD = 0.5f;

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
