#ifndef DTENGINE_UISYSTEM_H
#define DTENGINE_UISYSTEM_H

#include "system/InternalSystem.hpp"
#include "ui/GUIContext.hpp"
#include "ui/UIDrawList.hpp"
#include "ui/UILayout.hpp"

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

    // Track with a fill from its left edge, inset by the track's padding.
    // Not interactive (no ID), but blocks and catches the mouse like a widget
    void ProgressBar(const Rect& rect, float value, float min, float max,
                     const GUIStyle& trackStyle, const GUIStyle& fillStyle);

    // Widgets with sprites catch the mouse (hover, click and the solid stamp)
    // only on the opaque pixels of the sprite of their current state, 9-sliced
    // as drawn; a part without a sprite catches it in its whole rect

    // Groups move the origin of what follows to the group's corner and clip it to the group
    void BeginGroup(const Rect& rect);
    void EndGroup();

    // Window size: this frame's during the GUI phase, the Window's otherwise
    Vector2 GetScreenSize() const;

    // The current container in local coordinates: {0, 0, w, h} of the
    // innermost group or area, or of the window
    Rect GetContainer() const;

    //
    // Automatic layout (GUILayout). Automatic lengths are the content's size;
    // percentages are of the current layout group's size. Rects come out
    // local to the current group, ready for the elements above.
    // Every group and area is a layout container of its own: GUILayout calls
    // inside a BeginGroup lay out from the group's corner, and EndGroup
    // drops that layout
    //

    // A group (offset and clip, like BeginGroup) with a vertical layout root
    // filling it. Closed only by LayoutEndArea
    void LayoutBeginArea(const Rect& rect);

    // An area sized by its contents as measured on the last frame (see
    // UILayout::PushMeasuredRoot), its pivot point placed at position (local
    // to the current group). Keyed by explicitId, or by its order among the
    // scope's automatic areas. Without a measure (first frame drawn) it's
    // laid out with a zero-sized clip: measured, but invisible and inert
    void LayoutBeginArea(const Vector2& position, Anchor pivot, std::string_view explicitId);

    void LayoutEndArea();

    // width/height fix the group's size in its parent. With a style (null =
    // none), the group draws its normal look behind its contents and insets
    // them by its padding
    void LayoutBeginGroup(bool horizontal, const GUILength& width, const GUILength& height,
                          const GUIStyle* style = nullptr);
    void LayoutEndGroup(bool horizontal);

    // Places the next item; contentSize is its natural size
    Rect LayoutNextRect(const Vector2& contentSize, const GUILength& width, const GUILength& height);
    void LayoutSpace(float pixels);

    // Natural sizes of the widgets that aren't just their text (CalcSize)
    Vector2 CalcToggleSize(std::string_view text, const GUIStyle& style);
    Vector2 CalcSliderSize(const GUIStyle& thumbStyle);
    Vector2 CalcProgressBarSize() const;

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
    // Toggle and Slider. over: the mouse is on the widget's shape (see
    // IsMouseOverPart). Also records the widget as the last item. Disabled
    // widgets only block the mouse, like an Image
    ItemState BeginItem(GUIID id, bool over);

    // Hover and press as known before this frame's input (hover is resolved
    // one frame late anyway): picks the sprite whose shape is hit-tested
    // before BeginItem decides the frame's state. All false while disabled
    ItemState PeekItem(GUIID id) const;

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
    // when there's no sprite. Both pass through Tinted. Drawing only: the
    // widget makes the same part solid with AddSolidPart
    void DrawBackground(const Rect& rect, const GUIStyle& style, VisualState state);

    // Mouse over one part of a widget (screenRect, in window pixels, inside
    // the clip): on an opaque pixel of the sprite drawn over it (9-sliced by
    // border), or anywhere in the rect when spriteIndex is -1
    bool IsMouseOverPart(const Rect& screenRect, int spriteIndex, const GUIBorder& border);

    // Makes the part catch the mouse, by the same rule: the sprite's opaque
    // pixels (solid stamp and IsPointerOverUI), or the whole rect
    void AddSolidPart(const Rect& screenRect, int spriteIndex, const GUIBorder& border);

    // color multiplied by the global color, and faded when disabled
    Vector4 Tinted(const Vector4& value) const;

    // Rect local to the current group, in window pixels
    Rect ToScreen(const Rect& rect) const;

    // Pushes a group (window pixels) and its clip: the group's rect, or with
    // clip false the current clip again (the group only moves the origin)
    void PushGroup(const Rect& screenRect, bool layoutArea, bool clip = true);

    // Pops the top group and its clip
    void PopGroup();

    // Layout entries that belong to the containers below the current one
    // (the current group's layoutBase, 0 without groups)
    std::size_t GetLayoutBase() const;

    // Without an open layout in the current container, starts its implicit
    // root: the container as a vertical layout, at its local (0, 0)
    void EnsureLayoutRoot();

    // A GUILayout length in pixels, or -1 (automatic) for the layout. A
    // percentage of a size the group doesn't define falls back to automatic
    // (warned once). Needs a layout root
    float ResolveLayoutLength(const GUILength& length, bool horizontalAxis);

    // A GUILayout group with a style, waiting for its End to know its rect
    struct LayoutBackground
    {
        // Copied: the caller may pass a temporary style to Begin*
        GUIStyle style;

        // Where its contents started: the background is moved back here
        UIDrawList::Mark mark;

        // GUIContext hover serial at Begin, to tell whether a content took the mouse
        std::uint32_t hoverSerial = 0;

        // Layout stack size with the group open
        std::size_t layoutDepth = 0;
    };

    // Draws a group's background over its final rect (window pixels), behind
    // its contents, and makes it block and catch the mouse where nothing of
    // its contents did
    void DrawLayoutBackground(const LayoutBackground& background, const Rect& screenRect);

    // Drops the backgrounds of groups the layout already closed without their
    // End (left open inside an area or group that was closed); their contents
    // stay drawn, without a background
    void DropOrphanBackgrounds();

    // Resets what one OnGUI may change and must not leak into the next one
    void ResetScopeState();

    // Mouse inside the rect and inside the current clip
    bool IsMouseOver(const Rect& rect) const;

    // Makes the window catch the mouse over the rect (clipped)
    void AddSolidRect(const Rect& rect);

    // Draws text inside the rect shrunk by the style's padding, placed by the
    // style's alignment, in its font, font size and text color
    void DrawStyledText(const Rect& rect, std::string_view text, const GUIStyle& style);

    // The style's font, or the default font (0) when its index is invalid
    // (warned once per index)
    const Font& ResolveFont(int fontIndex);

    // The style's text height, or the font's default size when it asks for none (<= 0)
    static float ResolveFontSize(const GUIStyle& style, const Font& font);

    // A sprite drawn this frame, kept for hit-testing its opaque pixels
    struct SolidSprite
    {
        int spriteIndex;
        Rect rect;
        Rect clip;
        GUIBorder border;       // 9-slice as drawn; zero for a stretched Image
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

    // Whether point falls on an opaque pixel of the sprite drawn over rect
    // (9-sliced by border; zero = stretched). Uses the same texel and rule as
    // the ui_solid.frag stamp
    bool IsSpriteOpaqueAt(int spriteIndex, const Rect& rect, const GUIBorder& border, const Vector2& point) const;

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
    struct GroupEntry
    {
        Rect rect;
        bool layoutArea = false;    // opened by GUILayout::BeginArea, not GUI::BeginGroup

        // Layout stack size when the group opened: the entries above it
        // belong to this group's layout
        std::size_t layoutBase = 0;

        // Key of an automatically sized area (0 = any other group)
        GUIID autoAreaId = 0;
    };
    std::vector<GroupEntry> groupStack;

    // GUILayout groups of the current OnGUI. Empty between components
    UILayout layout;

    // Open GUILayout groups with a style, innermost last. Empty between components
    std::vector<LayoutBackground> layoutBackgrounds;

    // Natural size of each automatically sized area, as measured on the last
    // frame and on this one. Areas not drawn in a frame are forgotten
    std::unordered_map<GUIID, Vector2> autoAreaSizes;
    std::unordered_map<GUIID, Vector2> autoAreaSizesThisFrame;

    // Automatic areas without an id begun so far in this scope (their key)
    std::uint32_t autoAreaCounter = 0;

    // Natural size of a GUILayout slider: height, and minimum width (the
    // width also fits at least 4 thumbs)
    static constexpr float LAYOUT_SLIDER_HEIGHT = 20.0f;
    static constexpr float LAYOUT_SLIDER_WIDTH = 120.0f;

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
