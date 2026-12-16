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
    // Elements. Every rect is local to the current group (window pixels
    // when there's none)
    //

    // Sprite stretched over the rect. Blocks hover and catches the mouse on
    // the opaque pixels of its texture (texel alpha > SOLID_ALPHA_THRESHOLD);
    // the tint's alpha doesn't count
    void Image(const Rect& rect, int spriteIndex, const Vector4& tint);

    // Text only: no background, not solid, doesn't block hover
    void Label(const Rect& rect, std::string_view text, const GUIStyle& style);

    // Sprite of GUI::Image without a sprite: the engine's internal white
    // square (images/square.png, loaded first by the RenderingSystem)
    static constexpr int DEFAULT_SPRITE = 0;

    // Draws the button and returns true on the frame a click completes
    // (pressed and released over it). An empty id falls back to text
    bool ButtonBehavior(const Rect& rect, std::string_view text, std::string_view id, const GUIStyle& style);

    // Check box with text on its right; returns !value on the frame a click
    // completes. style draws the box and text, checkStyle the check mark
    bool Toggle(const Rect& rect, bool value, std::string_view text, std::string_view id,
                const GUIStyle& style, const GUIStyle& checkStyle);

    // Track and thumb; while dragged the value follows the mouse X, even
    // outside the rect. Always returns a value clamped to [min, max]
    float HorizontalSlider(const Rect& rect, float value, float min, float max, std::string_view id,
                           const GUIStyle& sliderStyle, const GUIStyle& thumbStyle);

    // Groups move the origin of what follows to the group's corner and clip it to the group
    void BeginGroup(const Rect& rect);
    void EndGroup();

    //
    // State of the current component's OnGUI (reset for every component)
    //

    void SetColor(const Vector4& value) { color = value; }
    const Vector4& GetColor() const { return color; }

    void SetEnabled(bool value) { enabled = value; }
    bool IsEnabled() const { return enabled; }

    // Mouse over the last interactive widget drawn in this scope
    bool IsItemHovered() const;

    // Mouse over the widget with this key (explicit id or text) in the current ID scope
    bool IsItemHovered(std::string_view id) const;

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

    // Draws text centered on the window, in the default font, on the bound
    // framebuffer. For engine messages drawn instead of the GUI (e.g. no camera)
    void RenderMessage(std::string_view text);

    // Stamps this frame's interactive rects on the bound framebuffer (the solid FBO)
    void RenderSolid();

    // ID of a widget: explicitId if given, otherwise its text, otherwise
    // (both empty) an automatic ID from the scope's widget counter. Warns
    // once when two widgets of the same scope end up with the same ID
    GUIID ResolveID(std::string_view text, std::string_view explicitId);

    // Interaction of one frame of a widget (see BeginItem)
    struct ItemState
    {
        bool hovered = false;       // under the mouse, and topmost
        bool held = false;          // active: pressed on it and not released yet
        bool activated = false;     // became active this frame
        bool released = false;      // the mouse was released this frame while active
    };

    // Hover, press and release of an interactive widget, shared by Button,
    // Toggle and Slider. Also records the widget as the last item. Disabled
    // widgets only block the mouse, like an Image. screenRect is in window pixels
    ItemState BeginItem(const Rect& screenRect, GUIID id);

    // Which of a style's per-state looks (color or sprite) a widget shows
    enum class VisualState { Normal, Hover, Active };

    // Button and Toggle: pressed only while held with the mouse still over it
    static VisualState PressState(bool hovered, bool held);

    // Background color for the state
    static const Vector4& StateColor(const GUIStyle& style, VisualState state);

    // The style's sprite for the state (its own, else normalSprite), or -1
    // when it has none or the index is invalid (warned once per index)
    int ResolveStyleSprite(const GUIStyle& style, VisualState state);

    // The state's sprite over rect (9-sliced by style.border), or its color
    // when there's no sprite. Both pass through Tinted
    void DrawBackground(const Rect& rect, const GUIStyle& style, VisualState state);

    // color multiplied by the global color, and faded when disabled
    Vector4 Tinted(const Vector4& value) const;

    // Rect local to the current group, in window pixels
    Rect ToScreen(const Rect& rect) const;

    // Resets what one OnGUI may change and must not leak into the next one
    void ResetScopeState();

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

    // Geometry of RenderMessage, rebuilt on every call
    UIDrawList messageList;

    // By sprite index. Never dropped: loaded sprites are never unloaded
    std::unordered_map<int, AlphaMask> alphaMasks;

    // Must match ui_solid.frag. Above half opacity, so soft edges don't block
    static constexpr float SOLID_ALPHA_THRESHOLD = 0.5f;

    // True between BeginFrame and EndFrame
    bool inGUIPhase = false;

    // No active camera at BeginFrame: OnGUI runs, but the GUI is neither
    // drawn nor interactive this frame
    bool hiddenThisFrame = false;

    // Component whose OnGUI is running; null between components
    const Component* currentComponent = nullptr;

    // ID stack height right after the current component's own ID was pushed.
    // PopID can't go below it
    std::size_t scopeIDStackBase = 0;

    // Open groups, in window pixels (the top one is the current origin and clip).
    // Empty between components
    std::vector<Rect> groupStack;

    // Widgets without a key drawn so far in this scope (see ResolveID)
    std::uint32_t autoIdCounter = 0;

    // Set by GUI::SetColor/SetEnabled, reset for every component
    Vector4 color { 1.0f, 1.0f, 1.0f, 1.0f };
    bool enabled = true;

    // Alpha multiplier of everything drawn while disabled
    static constexpr float DISABLED_ALPHA = 0.5f;

    // Last interactive widget drawn in this scope, for IsItemHovered()
    struct LastItem
    {
        GUIID id = 0;
        bool hovered = false;
    };
    LastItem lastItem;

    // Mouse X minus the thumb's center when the active slider was grabbed
    // by its thumb (0 when grabbed by the track, so the thumb jumps to the mouse)
    float sliderDragOffset = 0.0f;

    // Problems already logged (see WarnOnce)
    std::unordered_set<std::string> warnedKeys;
};

}

#endif
