#include "system/UISystem.hpp"

#include "ui/Font.hpp"
#include "ui/NineSlice.hpp"
#include "ui/UIRenderer.hpp"
#include "system/SystemRegistry.hpp"
#include "system/RenderingSystem.hpp"
#include "system/InputSystem.hpp"

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/Sprite.hpp>
#include <DTEngine/Window.hpp>

#include <algorithm>
#include <cmath>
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
    groupStack.clear();
    ResetScopeState();

    windowSize = Window::GetInstance()->GetSize();
    drawList.Reset(Rect{ 0.0f, 0.0f, windowSize.x, windowSize.y });
    solidSpriteList.Reset(Rect{ 0.0f, 0.0f, windowSize.x, windowSize.y });
    solidRects.clear();
    solidSprites.clear();

    // Input was read at the start of the frame and its per-frame flags are
    // only cleared after rendering, so this matches what gameplay saw
    InputSystem* input = SystemRegistry::GetSystem<InputSystem>();
    mouse.position = input->GetMousePosition();
    mouse.down = input->GetMouseButtonDown(DTK_MOUSEL);
    mouse.up = input->GetMouseButtonUp(DTK_MOUSEL);

    // Without a camera the GUI isn't drawn (see RenderingSystem::RenderCycle).
    // OnGUI still runs, but the mouse is kept away from it: nothing hovers,
    // presses or clicks what nobody can see
    hiddenThisFrame = !SystemRegistry::GetSystem<RenderingSystem>()->HasActiveCamera();
    if (hiddenThisFrame) {
        mouse.position = Vector2(-1.0e6f, -1.0e6f);
        mouse.down = false;
        mouse.up = false;

        // A slider dragged when the camera went away is let go, instead of
        // following the far-away mouse to its minimum
        context.ClearActive();
    }

    inGUIPhase = true;
}

void UISystem::EndFrame()
{
    inGUIPhase = false;

    context.EndFrame();

    // A hidden GUI catches nothing: IsPointerOverUI must not answer for it
    if (hiddenThisFrame) {
        solidRects.clear();
        solidSprites.clear();
        solidSpriteList.Reset(Rect{ 0.0f, 0.0f, windowSize.x, windowSize.y });
    }

    // IsPointerOverUI in the next frame's Update must see this frame's UI
    lastFrameSolidRects = solidRects;
    lastFrameSolidSprites = solidSprites;

    // Automatic areas not drawn this frame are forgotten: when they come
    // back, they're measured again instead of using a stale size
    autoAreaSizes = std::move(autoAreaSizesThisFrame);
    autoAreaSizesThisFrame.clear();
}

void UISystem::Render()
{
    renderer->Render(drawList, windowSize);
}

void UISystem::RenderMessage(std::string_view text)
{
    Rect screen { 0.0f, 0.0f, windowSize.x, windowSize.y };

    messageList.Reset(screen);
    const Font& font = ResolveFont(0);
    messageList.AddText(font, font.GetDefaultSize(), screen, text, Vector4(1.0f, 1.0f, 1.0f, 1.0f), TextAnchor::MiddleCenter);

    renderer->Render(messageList, windowSize);
}

void UISystem::RenderSolid()
{
    renderer->StampSolid(solidRects, solidSpriteList, windowSize);
}

void UISystem::ResetState()
{
    context.Reset();
    currentComponent = nullptr;
    scopeIDStackBase = 0;
    groupStack.clear();
    ResetScopeState();
    sliderDragOffset = 0.0f;

    lastFrameSolidRects.clear();
    lastFrameSolidSprites.clear();

    autoAreaSizes.clear();
    autoAreaSizesThisFrame.clear();
}

bool UISystem::IsPointerOverUI() const
{
    Vector2 mousePosition = SystemRegistry::GetSystem<InputSystem>()->GetMousePosition();

    for (const Rect& rect : lastFrameSolidRects)
        if (rect.Contains(mousePosition))
            return true;

    for (const SolidSprite& sprite : lastFrameSolidSprites)
        if (IsOverSolidSprite(sprite, mousePosition))
            return true;

    return false;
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

    // Color, enabled, last item and automatic IDs belong to one OnGUI: a
    // forgotten SetEnabled(false) doesn't disable another script's GUI
    ResetScopeState();
}

void UISystem::EndComponentScope()
{
    std::size_t leftover = context.GetIDStackSize() - scopeIDStackBase;
    if (leftover > 0) {
        std::cerr << "[GUI] OnGUI of '" << GetCurrentScopeName() << "' left "
                  << leftover << " PushID without PopID, restoring\n";
    }

    std::size_t openLayoutGroups = layout.CountOpen(UILayout::Kind::Group);
    if (openLayoutGroups > 0) {
        std::cerr << "[GUI] OnGUI of '" << GetCurrentScopeName() << "' left " << openLayoutGroups
                  << " GUILayout::BeginVertical/BeginHorizontal without End, restoring\n";
    }

    // The implicit root needs no closing; areas do
    std::size_t openAreas = layout.CountOpen(UILayout::Kind::Area);
    if (openAreas > 0) {
        std::cerr << "[GUI] OnGUI of '" << GetCurrentScopeName() << "' left " << openAreas
                  << " GUILayout::BeginArea without EndArea, restoring\n";
    }
    layout.Reset();
    layoutBackgrounds.clear();

    // Areas are groups too, but were already reported above
    std::size_t openGroups = (std::size_t)std::count_if(groupStack.begin(), groupStack.end(),
                                                        [](const GroupEntry& group) { return !group.layoutArea; });
    if (openGroups > 0) {
        std::cerr << "[GUI] OnGUI of '" << GetCurrentScopeName() << "' left "
                  << openGroups << " BeginGroup without EndGroup, restoring\n";
    }

    // Each open group pushed one clip rect
    while (!groupStack.empty())
        PopGroup();

    // Also drops the component's own ID pushed in BeginComponentScope
    context.TruncateIDStack(scopeIDStackBase - 1);

    currentComponent = nullptr;
    scopeIDStackBase = 0;
}

//
// ELEMENTS
//

void UISystem::Label(const Rect& localRect, std::string_view text, const GUIStyle& style)
{
    // Pure decoration: text floating over the desktop must not eat clicks
    DrawStyledText(ToScreen(localRect), text, style);
}

void UISystem::Image(const Rect& localRect, int spriteIndex, const Vector4& tint)
{
    Rect rect = ToScreen(localRect);

    RenderingSystem* rendering = SystemRegistry::GetSystem<RenderingSystem>();
    if (!rendering->IsValidSpriteIndex(spriteIndex)) {
        if (WarnOnce("GUI::Image:" + std::to_string(spriteIndex))) {
            std::cerr << "[GUI] Image: invalid sprite index " << spriteIndex
                      << " in OnGUI of '" << GetCurrentScopeName() << "', ignoring\n";
        }
        return;
    }

    const Sprite& sprite = rendering->GetSprite(spriteIndex);

    // An image on top of a widget hides it from the mouse, like it hides it
    // from the eye, but only on the opaque pixels of its texture; panels drawn
    // before their widgets don't get in the way. The tint's alpha doesn't
    // count: an invisible image still blocks
    const GUIBorder stretched {};
    if (IsMouseOverPart(rect, spriteIndex, stretched))
        context.SetHoverCandidate(GUIContext::BLOCKING_ID);

    // stb_image loads images flipped (texture row 0 is the image's bottom),
    // so the top of the rect samples v = 1
    const Vector2 uvTopLeft(0.0f, 1.0f);
    const Vector2 uvBottomRight(1.0f, 0.0f);
    drawList.AddImage(sprite.texId, rect, uvTopLeft, uvBottomRight, Tinted(tint));

    // Solid where opaque: the same quad goes to the stamp of the solid FBO,
    // under the same clip, and is kept for IsPointerOverUI
    AddSolidPart(rect, spriteIndex, stretched);
}

bool UISystem::ButtonBehavior(const Rect& localRect, std::string_view text, std::string_view explicitId,
                              const GUIStyle& style)
{
    Rect rect = ToScreen(localRect);
    GUIID id = ResolveID(text, explicitId);

    // Hit-tested by the shape of the sprite it's showing (the whole rect without one)
    ItemState peek = PeekItem(id);
    int peekSprite = ResolveStyleSprite(style, PressState(peek.hovered, peek.held));
    ItemState state = BeginItem(id, IsMouseOverPart(rect, peekSprite, style.border));

    VisualState visual = PressState(state.hovered, state.held);
    DrawBackground(rect, style, visual);
    DrawStyledText(rect, text, style);
    AddSolidPart(rect, ResolveStyleSprite(style, visual), style.border);

    // Releasing outside the button cancels the click
    return state.released && state.hovered;
}

bool UISystem::Toggle(const Rect& localRect, bool value, std::string_view text, std::string_view explicitId,
                      const GUIStyle& style, const GUIStyle& checkStyle)
{
    Rect rect = ToScreen(localRect);
    GUIID id = ResolveID(text, explicitId);

    // Square box at the left edge, vertically centered
    float side = std::max(0.0f, std::min(rect.height - 2.0f * style.padding, rect.width));
    Rect box { rect.x + style.padding, rect.y + (rect.height - side) * 0.5f, side, side };

    // Without a box sprite the whole rect (box and text) is clickable, like
    // in Unity. With one, only its opaque pixels (and the check's, when on):
    // the text lets the mouse through
    ItemState peek = PeekItem(id);
    VisualState peekVisual = PressState(peek.hovered, peek.held);
    int peekBox = ResolveStyleSprite(style, peekVisual);
    int peekCheck = value ? ResolveStyleSprite(checkStyle, peekVisual) : -1;

    bool over = false;
    if (peekBox >= 0) {
        over = IsMouseOverPart(box, peekBox, style.border)
            || (peekCheck >= 0 && IsMouseOverPart(box, peekCheck, checkStyle.border));
    }
    else {
        over = IsMouseOverPart(rect, -1, style.border);
    }

    ItemState state = BeginItem(id, over);
    if (state.released && state.hovered)
        value = !value;

    VisualState visual = PressState(state.hovered, state.held);
    DrawBackground(box, style, visual);

    // Shows the value after this frame's click, so the check never lags a frame.
    // A check sprite covers the whole box (its art brings its own margin); a
    // plain color fills a square inset into it
    if (value) {
        if (ResolveStyleSprite(checkStyle, visual) >= 0) {
            DrawBackground(box, checkStyle, visual);
        }
        else {
            float inset = side * 0.25f;
            Rect check { box.x + inset, box.y + inset, side - 2.0f * inset, side - 2.0f * inset };
            drawList.AddRectFilled(check, Tinted(StateColor(checkStyle, visual)));
        }
    }

    // Text to the right of the box (DrawStyledText adds the padding again as the gap)
    float textX = box.x + box.width;
    Rect textRect { textX, rect.y, std::max(0.0f, rect.x + rect.width - textX), rect.height };
    DrawStyledText(textRect, text, style);

    // Solid by what's on screen now: the final state's sprites and value
    int boxSprite = ResolveStyleSprite(style, visual);
    if (boxSprite >= 0) {
        AddSolidPart(box, boxSprite, style.border);

        int checkSprite = value ? ResolveStyleSprite(checkStyle, visual) : -1;
        if (checkSprite >= 0)
            AddSolidPart(box, checkSprite, checkStyle.border);
    }
    else {
        AddSolidRect(rect);
    }

    return value;
}

float UISystem::HorizontalSlider(const Rect& localRect, float value, float min, float max,
                                 std::string_view explicitId,
                                 const GUIStyle& sliderStyle, const GUIStyle& thumbStyle)
{
    Rect rect = ToScreen(localRect);

    // No text: the explicit id or an automatic ID
    GUIID id = ResolveID({}, explicitId);

    // min > max makes an inverted slider; the value is kept inside either way
    float low = std::min(min, max);
    float high = std::max(min, max);
    value = std::clamp(value, low, high);

    // Square thumb, or with a sprite as tall as the slider and as wide as the
    // sprite's aspect ratio gives (a round thumb stays round)
    float thumbWidth = std::max(0.0f, std::min(rect.height, rect.width));
    float thumbHeight = thumbWidth;

    int thumbSprite = ResolveStyleSprite(thumbStyle, VisualState::Normal);
    if (thumbSprite >= 0) {
        const Sprite& sprite = SystemRegistry::GetSystem<RenderingSystem>()->GetSprite(thumbSprite);
        float aspect = sprite.height > 0 ? (float)sprite.width / (float)sprite.height : 1.0f;

        thumbHeight = std::max(0.0f, rect.height);
        thumbWidth = std::clamp(thumbHeight * aspect, 0.0f, std::max(0.0f, rect.width));
    }

    // The thumb's center travels between half a thumb from each end
    float travelStart = rect.x + thumbWidth * 0.5f;
    float travel = rect.width - thumbWidth;

    auto ThumbCenter = [&](float v) {
        float t = (max == min) ? 0.0f : std::clamp((v - min) / (max - min), 0.0f, 1.0f);
        return travelStart + t * travel;
    };

    auto ThumbRect = [&](float v) {
        return Rect { ThumbCenter(v) - thumbWidth * 0.5f, rect.y + (rect.height - thumbHeight) * 0.5f,
                      thumbWidth, thumbHeight };
    };

    // The track never looks pressed; the thumb does for the whole drag, even off the rect
    auto TrackState = [](const ItemState& s) { return s.hovered ? VisualState::Hover : VisualState::Normal; };
    auto ThumbState = [](const ItemState& s) {
        return s.held ? VisualState::Active : s.hovered ? VisualState::Hover : VisualState::Normal;
    };

    // Hit-tested by the track and the thumb (at the incoming value), each by
    // the shape of the sprite it's showing, or by its rect without one
    ItemState peek = PeekItem(id);
    bool over = IsMouseOverPart(rect, ResolveStyleSprite(sliderStyle, TrackState(peek)), sliderStyle.border)
             || IsMouseOverPart(ThumbRect(value), ResolveStyleSprite(thumbStyle, ThumbState(peek)), thumbStyle.border);

    ItemState state = BeginItem(id, over);

    if (state.activated) {
        // Grabbed by the thumb: keeps the grab point under the mouse instead of jumping
        float center = ThumbCenter(value);
        bool onThumb = std::abs(mouse.position.x - center) <= thumbWidth * 0.5f;
        sliderDragOffset = onThumb ? mouse.position.x - center : 0.0f;
    }

    // While held the value follows the mouse X, even outside the rect
    if (state.held && travel > 0.0f) {
        float t = std::clamp((mouse.position.x - sliderDragOffset - travelStart) / travel, 0.0f, 1.0f);
        value = std::clamp(min + t * (max - min), low, high);
    }

    VisualState trackVisual = TrackState(state);
    DrawBackground(rect, sliderStyle, trackVisual);

    VisualState thumbVisual = ThumbState(state);
    Rect thumb = ThumbRect(value);
    DrawBackground(thumb, thumbStyle, thumbVisual);

    AddSolidPart(rect, ResolveStyleSprite(sliderStyle, trackVisual), sliderStyle.border);
    AddSolidPart(thumb, ResolveStyleSprite(thumbStyle, thumbVisual), thumbStyle.border);

    return value;
}

void UISystem::ProgressBar(const Rect& localRect, float value, float min, float max,
                           const GUIStyle& trackStyle, const GUIStyle& fillStyle)
{
    Rect rect = ToScreen(localRect);

    // min > max fills from the same side, by the inverted fraction (like the slider)
    float t = (max == min) ? 0.0f : std::clamp((value - min) / (max - min), 0.0f, 1.0f);

    // The track's padding insets the fill area (0 = the fill touches the edges)
    float padding = std::max(0.0f, trackStyle.padding);
    Rect area {
        rect.x + padding,
        rect.y + padding,
        std::max(0.0f, rect.width - 2.0f * padding),
        std::max(0.0f, rect.height - 2.0f * padding)
    };
    Rect fill { area.x, area.y, area.width * t, area.height };
    bool hasFill = fill.width > 0.0f && fill.height > 0.0f;

    // No states: only the normal look of each style
    int trackSprite = ResolveStyleSprite(trackStyle, VisualState::Normal);
    int fillSprite = hasFill ? ResolveStyleSprite(fillStyle, VisualState::Normal) : -1;

    // Not interactive, but on top of what's under it, like an Image: blocks
    // by the same shape a widget would catch the mouse with
    bool over = IsMouseOverPart(rect, trackSprite, trackStyle.border)
             || (hasFill && IsMouseOverPart(fill, fillSprite, fillStyle.border));
    if (over)
        context.SetHoverCandidate(GUIContext::BLOCKING_ID);

    // A fill sprite is 9-sliced into the filled width, not cropped
    DrawBackground(rect, trackStyle, VisualState::Normal);
    if (hasFill)
        DrawBackground(fill, fillStyle, VisualState::Normal);

    AddSolidPart(rect, trackSprite, trackStyle.border);
    if (hasFill)
        AddSolidPart(fill, fillSprite, fillStyle.border);
}

void UISystem::BeginGroup(const Rect& localRect)
{
    // Nested groups are local to their parent
    PushGroup(ToScreen(localRect), false);
}

void UISystem::EndGroup()
{
    if (groupStack.empty()) {
        std::cerr << "[GUI] EndGroup without a matching BeginGroup in OnGUI of '"
                  << GetCurrentScopeName() << "', ignoring\n";
        return;
    }

    // Closing an area would leave its layout root behind
    if (groupStack.back().layoutArea) {
        std::cerr << "[GUI] EndGroup would close a GUILayout::BeginArea in OnGUI of '"
                  << GetCurrentScopeName() << "' (use GUILayout::EndArea), ignoring\n";
        return;
    }

    // The group's own layout ends with it (its implicit root silently)
    std::size_t openLayoutGroups = layout.PopTo(groupStack.back().layoutBase);
    if (openLayoutGroups > 0) {
        std::cerr << "[GUI] EndGroup in OnGUI of '" << GetCurrentScopeName() << "' with "
                  << openLayoutGroups << " GUILayout::BeginVertical/BeginHorizontal still open, closing them\n";
    }
    DropOrphanBackgrounds();

    PopGroup();
}

//
// RESPONSIVENESS
//

Vector2 UISystem::GetScreenSize() const
{
    // In the GUI phase, the size every rect of this frame is laid out on
    if (inGUIPhase)
        return windowSize;

    Window* window = Window::GetInstance();
    return window ? window->GetSize() : Vector2(0.0f, 0.0f);
}

Rect UISystem::GetContainer() const
{
    if (!groupStack.empty()) {
        const Rect& group = groupStack.back().rect;
        return Rect { 0.0f, 0.0f, group.width, group.height };
    }

    Vector2 size = GetScreenSize();
    return Rect { 0.0f, 0.0f, size.x, size.y };
}

//
// LAYOUT
//

void UISystem::LayoutBeginArea(const Rect& localRect)
{
    Rect rect = ToScreen(localRect);
    PushGroup(rect, true);

    // Local to the area's group, like the rects inside a BeginGroup
    layout.PushRoot(UILayout::Kind::Area, Rect { 0.0f, 0.0f, rect.width, rect.height });
}

void UISystem::LayoutBeginArea(const Vector2& localPosition, Anchor pivot, std::string_view explicitId)
{
    // Not a widget: keyed apart from ResolveID, so it neither registers a
    // widget ID nor shifts the automatic IDs of the scope's sliders
    GUIID id = explicitId.empty()
        ? context.GetID("##AutoArea" + std::to_string(autoAreaCounter++))
        : context.GetID("##AutoArea:" + std::string(explicitId));

    // Without last frame's measure, a zero size: the zero-sized clip hides
    // everything inside and keeps the mouse away from it (drawing, hit-tests
    // and the solid lists all respect the clip) while the layout measures it
    auto it = autoAreaSizes.find(id);
    bool measured = it != autoAreaSizes.end();
    Vector2 size = measured ? it->second : Vector2(0.0f, 0.0f);

    // The area's own pivot point lands on position (same factors as
    // GUI::Anchored), on whole pixels so the text inside stays sharp
    int index = static_cast<int>(pivot);
    float hx = (float)(index % 3) * 0.5f;
    float vy = (float)(index / 3) * 0.5f;
    Rect local {
        std::round(localPosition.x - size.x * hx),
        std::round(localPosition.y - size.y * vy),
        size.x, size.y
    };

    // Clipped only while it's measured (zero-sized clip: invisible and inert).
    // Once measured it already fits its contents, so it doesn't clip: what's
    // placed past its edges on purpose (e.g. a close button on a corner)
    // shows and catches the mouse, under the enclosing clip
    PushGroup(ToScreen(local), true, !measured);
    groupStack.back().autoAreaId = id;

    // Items stretch to last frame's natural width: the widest one sets it
    layout.PushMeasuredRoot(measured ? size.x : -1.0f);
}

void UISystem::LayoutEndArea()
{
    if (!layout.HasArea()) {
        std::cerr << "[GUI] GUILayout::EndArea without a matching BeginArea in OnGUI of '"
                  << GetCurrentScopeName() << "', ignoring\n";
        return;
    }

    // An automatic area closed with nothing left open records what its
    // contents measured, for next frame's size. Left unbalanced, it records
    // nothing and is measured again next frame
    if (layout.GetTopKind() == UILayout::Kind::Area && !groupStack.empty()
        && groupStack.back().layoutArea && groupStack.back().autoAreaId != 0) {
        autoAreaSizesThisFrame[groupStack.back().autoAreaId] = layout.GetTopNaturalSize();
    }

    std::size_t openLayoutGroups = layout.PopArea();
    if (openLayoutGroups > 0) {
        std::cerr << "[GUI] GUILayout::EndArea in OnGUI of '" << GetCurrentScopeName() << "' with "
                  << openLayoutGroups << " BeginVertical/BeginHorizontal still open, closing them\n";
    }
    DropOrphanBackgrounds();

    // Every layout area has its group entry, and EndGroup never pops one, so
    // the area's entry is in the stack: pops down to it, it included
    std::size_t openGroups = 0;
    while (!groupStack.empty()) {
        bool area = groupStack.back().layoutArea;
        PopGroup();

        if (area)
            break;
        openGroups++;
    }

    if (openGroups > 0) {
        std::cerr << "[GUI] GUILayout::EndArea in OnGUI of '" << GetCurrentScopeName() << "' with "
                  << openGroups << " BeginGroup still open, closing them\n";
    }
}

void UISystem::LayoutBeginGroup(bool horizontal, const GUILength& width, const GUILength& height,
                                const GUIStyle* style)
{
    EnsureLayoutRoot();

    // Percentages of the group it opens in
    float w = ResolveLayoutLength(width, true);
    float h = ResolveLayoutLength(height, false);

    float padding = style ? std::max(0.0f, style->padding) : 0.0f;
    layout.BeginGroup(horizontal, w, h, skin.layoutSpacing, padding);

    // The rect is known only at the End: the background is drawn there and
    // moved back behind the contents, to where they start now
    if (style)
        layoutBackgrounds.push_back(LayoutBackground{ *style, drawList.GetMark(), context.GetHoverSerial(),
                                                      layout.GetSize() });
}

void UISystem::LayoutEndGroup(bool horizontal)
{
    const char* endName = horizontal ? "EndHorizontal" : "EndVertical";

    // Roots are never closed here (areas by EndArea, implicit roots by
    // EndGroup or the end of OnGUI), nor groups of an outer container (a
    // BeginVertical opened before the current BeginGroup)
    if (layout.GetSize() <= GetLayoutBase() || layout.GetTopKind() != UILayout::Kind::Group) {
        std::cerr << "[GUI] GUILayout::" << endName << " without a matching "
                  << (horizontal ? "BeginHorizontal" : "BeginVertical") << " in OnGUI of '"
                  << GetCurrentScopeName() << "', ignoring\n";
        return;
    }

    if (layout.IsTopHorizontal() != horizontal) {
        std::cerr << "[GUI] GUILayout::" << endName << " would close a "
                  << (horizontal ? "BeginVertical" : "BeginHorizontal") << " in OnGUI of '"
                  << GetCurrentScopeName() << "', ignoring\n";
        return;
    }

    std::size_t depth = layout.GetSize();
    Rect localRect = layout.EndGroup();

    // Only if this very group was begun with a style
    if (!layoutBackgrounds.empty() && layoutBackgrounds.back().layoutDepth == depth) {
        LayoutBackground background = std::move(layoutBackgrounds.back());
        layoutBackgrounds.pop_back();

        // Layout rects are local to the current group, like any GUI rect
        DrawLayoutBackground(background, ToScreen(localRect));
    }
}

void UISystem::DrawLayoutBackground(const LayoutBackground& background, const Rect& screenRect)
{
    const GUIStyle& style = background.style;

    // No states, like the ProgressBar track: only the normal look
    int spriteIndex = ResolveStyleSprite(style, VisualState::Normal);

    // Drawn last, then moved behind the contents (to where they started)
    UIDrawList::Mark contentsEnd = drawList.GetMark();
    DrawBackground(screenRect, style, VisualState::Normal);
    drawList.MoveSinceMark(contentsEnd, background.mark);

    // Blocks what's under the group, like an Image, but never its contents:
    // a content that took the mouse since Begin is above the background and
    // keeps it. The serial tells, since hit-tests run in draw order
    bool contentTookMouse = context.GetHoverSerial() != background.hoverSerial;
    if (!contentTookMouse && IsMouseOverPart(screenRect, spriteIndex, style.border))
        context.SetHoverCandidate(GUIContext::BLOCKING_ID);

    // The solid stamp and IsPointerOverUI are unions: their order doesn't matter
    AddSolidPart(screenRect, spriteIndex, style.border);
}

void UISystem::DropOrphanBackgrounds()
{
    while (!layoutBackgrounds.empty() && layoutBackgrounds.back().layoutDepth > layout.GetSize())
        layoutBackgrounds.pop_back();
}

Rect UISystem::LayoutNextRect(const Vector2& contentSize, const GUILength& width, const GUILength& height)
{
    EnsureLayoutRoot();

    float w = ResolveLayoutLength(width, true);
    float h = ResolveLayoutLength(height, false);
    return layout.Next(contentSize, w, h, skin.layoutSpacing);
}

void UISystem::LayoutSpace(float pixels)
{
    EnsureLayoutRoot();
    layout.Space(pixels);
}

Vector2 UISystem::CalcToggleSize(std::string_view text, const GUIStyle& style)
{
    // As Toggle draws it: padding, the box (as tall as the text, so it fits
    // rect height - 2 x padding), then the text with its padding on both sides
    Vector2 textSize = CalcSize(text, style);
    float side = std::max(0.0f, textSize.y - 2.0f * style.padding);

    return Vector2(textSize.x + style.padding + side, textSize.y);
}

Vector2 UISystem::CalcSliderSize(const GUIStyle& thumbStyle)
{
    // The thumb as HorizontalSlider sizes it: square, or with a sprite as
    // tall as the slider and as wide as its aspect ratio gives
    float thumbWidth = LAYOUT_SLIDER_HEIGHT;

    int thumbSprite = ResolveStyleSprite(thumbStyle, VisualState::Normal);
    if (thumbSprite >= 0) {
        const Sprite& sprite = SystemRegistry::GetSystem<RenderingSystem>()->GetSprite(thumbSprite);
        float aspect = sprite.height > 0 ? (float)sprite.width / (float)sprite.height : 1.0f;
        thumbWidth = LAYOUT_SLIDER_HEIGHT * aspect;
    }

    // Room for the thumb to travel
    return Vector2(std::max(LAYOUT_SLIDER_WIDTH, 4.0f * thumbWidth), LAYOUT_SLIDER_HEIGHT);
}

bool UISystem::IsItemHovered() const
{
    // A disabled widget never reports hover; while disabled, nothing does
    return enabled && lastItem.hovered;
}

bool UISystem::IsItemHovered(std::string_view id) const
{
    // Same key through the same ID stack gives the widget's ID. Read from
    // last frame's hover, so it works before or after the widget is drawn.
    // Widgets with an automatic ID can't be found by string
    return enabled && !id.empty() && context.IsHot(context.GetID(id));
}

//
// HELPERS
//

GUIID UISystem::ResolveID(std::string_view text, std::string_view explicitId)
{
    std::string_view key = explicitId.empty() ? text : explicitId;

    // Nothing to identify it by (e.g. a Slider without id): its position
    // among the scope's keyless widgets. Never a duplicate, but it changes
    // if a keyless widget before it is drawn only on some frames
    if (key.empty()) {
        GUIID autoId = context.GetAutoID(autoIdCounter++);
        context.RegisterID(autoId);
        return autoId;
    }

    GUIID id = context.GetID(key);

    if (!context.RegisterID(id)) {
        std::string scope = GetCurrentScopeName();
        if (WarnOnce("GUI::DuplicateID:" + scope + ":" + std::string(key))) {
            std::cerr << "[GUI] Duplicate ID '" << key << "' in OnGUI of '" << scope
                      << "'; the widgets share their state. Pass a distinct id or use GUI::PushID\n";
        }
    }

    return id;
}

UISystem::ItemState UISystem::PeekItem(GUIID id) const
{
    ItemState state;
    if (!enabled)
        return state;

    state.hovered = context.IsHot(id);
    state.held = context.GetActive() == id;
    return state;
}

UISystem::ItemState UISystem::BeginItem(GUIID id, bool over)
{
    ItemState state;

    // Disabled: still on top of what's under it, but inert. Not kept alive,
    // so a widget disabled mid-drag is released at EndFrame
    if (!enabled) {
        if (over)
            context.SetHoverCandidate(GUIContext::BLOCKING_ID);
        lastItem = { id, false };
        return state;
    }

    // Hover is resolved one frame late so the topmost widget wins (see GUIContext)
    if (over)
        context.SetHoverCandidate(id);
    state.hovered = over && context.IsHot(id);

    state.held = context.GetActive() == id;
    if (state.held)
        context.KeepActiveAlive(id);

    // Down before up: a press and release within the same frame still counts
    if (state.hovered && mouse.down) {
        context.SetActive(id);
        state.held = true;
        state.activated = true;
    }

    if (state.held && mouse.up) {
        state.released = true;
        context.ClearActive();
    }

    // The same hover the widget is colored with
    lastItem = { id, state.hovered };

    return state;
}

UISystem::VisualState UISystem::PressState(bool hovered, bool held)
{
    // Pressed shows only while the mouse is still over it
    if (held && hovered)
        return VisualState::Active;
    return hovered ? VisualState::Hover : VisualState::Normal;
}

const Vector4& UISystem::StateColor(const GUIStyle& style, VisualState state)
{
    switch (state) {
        case VisualState::Hover:  return style.hover;
        case VisualState::Active: return style.active;
        default:                  return style.normal;
    }
}

int UISystem::ResolveStyleSprite(const GUIStyle& style, VisualState state)
{
    int spriteIndex = style.normalSprite;
    if (state == VisualState::Hover && style.hoverSprite != -1)
        spriteIndex = style.hoverSprite;
    else if (state == VisualState::Active && style.activeSprite != -1)
        spriteIndex = style.activeSprite;

    if (spriteIndex == -1)
        return -1;

    if (!SystemRegistry::GetSystem<RenderingSystem>()->IsValidSpriteIndex(spriteIndex)) {
        if (WarnOnce("GUI::StyleSprite:" + std::to_string(spriteIndex))) {
            std::cerr << "[GUI] Invalid sprite index " << spriteIndex
                      << " in a GUIStyle; drawing its color instead\n";
        }
        return -1;
    }

    return spriteIndex;
}

void UISystem::DrawBackground(const Rect& rect, const GUIStyle& style, VisualState state)
{
    int spriteIndex = ResolveStyleSprite(style, state);
    if (spriteIndex < 0) {
        drawList.AddRectFilled(rect, Tinted(StateColor(style, state)));
        return;
    }

    // Untinted by the state (each state has its own sprite); only the
    // global color and the disabled fade apply. Drawn only: the widget is
    // solid by its rect, so the sprite never enters the solid lists
    const Sprite& sprite = SystemRegistry::GetSystem<RenderingSystem>()->GetSprite(spriteIndex);
    drawList.AddImageSliced(sprite.texId, rect, Vector2((float)sprite.width, (float)sprite.height),
                            style.border, Tinted(Vector4(1.0f, 1.0f, 1.0f, 1.0f)));
}

Vector4 UISystem::Tinted(const Vector4& value) const
{
    Vector4 result(value.x * color.x, value.y * color.y, value.z * color.z, value.w * color.w);
    if (!enabled)
        result.w *= DISABLED_ALPHA;
    return result;
}

Rect UISystem::ToScreen(const Rect& rect) const
{
    if (groupStack.empty())
        return rect;

    const Rect& group = groupStack.back().rect;
    return Rect { rect.x + group.x, rect.y + group.y, rect.width, rect.height };
}

void UISystem::PushGroup(const Rect& screenRect, bool layoutArea, bool clip)
{
    // Before an area pushes its root: the root belongs to the area
    groupStack.push_back(GroupEntry { screenRect, layoutArea, layout.GetSize() });

    // Always one clip entry per group, so PopGroup stays symmetric; without
    // clipping it repeats the current clip
    drawList.PushClipRect(clip ? screenRect : drawList.GetCurrentClip());
}

void UISystem::PopGroup()
{
    groupStack.pop_back();
    drawList.PopClipRect();
}

std::size_t UISystem::GetLayoutBase() const
{
    return groupStack.empty() ? 0 : groupStack.back().layoutBase;
}

void UISystem::EnsureLayoutRoot()
{
    // An area always has its root; a group or the window get one on first use
    if (layout.GetSize() > GetLayoutBase())
        return;

    // Local (0, 0) of the current container, as its rects are
    layout.PushRoot(UILayout::Kind::ImplicitRoot, GetContainer());
}

float UISystem::ResolveLayoutLength(const GUILength& length, bool horizontalAxis)
{
    Vector2 available = layout.GetAvailableSize();
    float size = horizontalAxis ? available.x : available.y;

    if (length.unit == GUILength::Unit::Percent && size < 0.0f) {
        const char* axis = horizontalAxis ? "width" : "height";
        std::string scope = GetCurrentScopeName();
        if (WarnOnce(std::string("GUILayout::UndefinedPercent:") + axis + ":" + scope)) {
            std::cerr << "[GUI] GUILayout: percentage " << axis << " in OnGUI of '" << scope
                      << "' inside a group without a defined " << axis
                      << " (e.g. a vertical group in a horizontal one, without a width, or an area sized by"
                      << " its contents); using the automatic size\n";
        }
        return -1.0f;
    }

    // Automatic is -1 for the layout; so is a negative pixel size
    return length.Resolve(size, -1.0f);
}

void UISystem::ResetScopeState()
{
    color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    enabled = true;
    lastItem = {};
    autoIdCounter = 0;
    autoAreaCounter = 0;
    layout.Reset();
    layoutBackgrounds.clear();
}

bool UISystem::IsMouseOver(const Rect& rect) const
{
    return rect.Contains(mouse.position) && drawList.GetCurrentClip().Contains(mouse.position);
}

void UISystem::AddSolidRect(const Rect& rect)
{
    Rect visible = drawList.GetCurrentClip().Intersect(rect);
    if (visible.width > 0.0f && visible.height > 0.0f)
        solidRects.push_back(visible);
}

bool UISystem::IsMouseOverPart(const Rect& screenRect, int spriteIndex, const GUIBorder& border)
{
    if (!IsMouseOver(screenRect))
        return false;

    if (spriteIndex < 0)
        return true;

    // Built before the test needs it (only the first time)
    GetAlphaMask(spriteIndex);
    return IsSpriteOpaqueAt(spriteIndex, screenRect, border, mouse.position);
}

void UISystem::AddSolidPart(const Rect& screenRect, int spriteIndex, const GUIBorder& border)
{
    if (spriteIndex < 0) {
        AddSolidRect(screenRect);
        return;
    }

    // The same sprite, 9-sliced as drawn, goes to the stamp of the solid FBO
    // under the same clip (ui_solid.frag keeps only its opaque texels), and
    // is kept for IsPointerOverUI
    const Sprite& sprite = SystemRegistry::GetSystem<RenderingSystem>()->GetSprite(spriteIndex);
    GetAlphaMask(spriteIndex);

    const Rect& clip = drawList.GetCurrentClip();
    solidSpriteList.PushClipRect(clip);
    solidSpriteList.AddImageSliced(sprite.texId, screenRect, Vector2((float)sprite.width, (float)sprite.height),
                                   border, Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    solidSpriteList.PopClipRect();

    solidSprites.push_back(SolidSprite{ spriteIndex, screenRect, clip, border });
}

Vector2 UISystem::CalcProgressBarSize() const
{
    // Same natural size as a slider
    return Vector2(LAYOUT_SLIDER_WIDTH, LAYOUT_SLIDER_HEIGHT);
}

void UISystem::DrawStyledText(const Rect& rect, std::string_view text, const GUIStyle& style)
{
    if (text.empty())
        return;

    // Padding on every side; a rect smaller than the padding leaves no room
    // (the text still overflows from its anchor point)
    Rect inner {
        rect.x + style.padding,
        rect.y + style.padding,
        std::max(0.0f, rect.width - 2.0f * style.padding),
        std::max(0.0f, rect.height - 2.0f * style.padding)
    };

    const Font& font = ResolveFont(style.font);
    drawList.AddText(font, ResolveFontSize(style, font), inner, text, Tinted(style.textColor), style.alignment);
}

const Font& UISystem::ResolveFont(int fontIndex)
{
    RenderingSystem* rendering = SystemRegistry::GetSystem<RenderingSystem>();
    if (rendering->IsValidFontIndex(fontIndex))
        return rendering->GetFont(fontIndex);

    if (WarnOnce("GUI::InvalidFont:" + std::to_string(fontIndex))) {
        std::cerr << "[GUI] Invalid font index " << fontIndex
                  << " in a GUIStyle; using the default font (0)\n";
    }
    return rendering->GetFont(0);
}

float UISystem::ResolveFontSize(const GUIStyle& style, const Font& font)
{
    return style.fontSize > 0.0f ? style.fontSize : font.GetDefaultSize();
}

Vector2 UISystem::CalcSize(std::string_view text, const GUIStyle& style)
{
    const Font& font = ResolveFont(style.font);
    Vector2 size = font.CalcTextSize(text, ResolveFontSize(style, font));
    return Vector2(size.x + 2.0f * style.padding, size.y + 2.0f * style.padding);
}

const UISystem::AlphaMask& UISystem::GetAlphaMask(int spriteIndex)
{
    auto [it, inserted] = alphaMasks.try_emplace(spriteIndex);
    if (inserted) {
        // One GPU readback per sprite, the first time the GUI draws it
        const Sprite& sprite = SystemRegistry::GetSystem<RenderingSystem>()->GetSprite(spriteIndex);

        AlphaMask& mask = it->second;
        mask.width = sprite.width;
        mask.height = sprite.height;
        mask.alpha = UIRenderer::ReadAlpha(sprite.texId, sprite.width, sprite.height);
    }

    return it->second;
}

bool UISystem::IsSpriteOpaqueAt(int spriteIndex, const Rect& rect, const GUIBorder& border,
                                const Vector2& point) const
{
    auto it = alphaMasks.find(spriteIndex);
    if (it == alphaMasks.end() || it->second.alpha.empty() || rect.width <= 0.0f || rect.height <= 0.0f)
        return false;

    const AlphaMask& mask = it->second;

    // Same math as ui_solid.frag over the quads AddImageSliced draws: the UV
    // under the point, then the unfiltered texel. The grid already flips v
    // (texture row 0 is the image's bottom)
    SliceGrid grid;
    if (!ComputeSliceGrid(rect, Vector2((float)mask.width, (float)mask.height), border, grid))
        return false;

    Vector2 uv = SliceUV(grid, point);
    float u = uv.x;
    float v = uv.y;

    int texelX = std::clamp((int)std::floor(u * mask.width), 0, mask.width - 1);
    int texelY = std::clamp((int)std::floor(v * mask.height), 0, mask.height - 1);

    float alpha = mask.alpha[(std::size_t)texelY * mask.width + texelX] / 255.0f;
    return alpha > SOLID_ALPHA_THRESHOLD;
}

bool UISystem::IsOverSolidSprite(const SolidSprite& sprite, const Vector2& point) const
{
    return sprite.clip.Contains(point) && sprite.rect.Contains(point)
        && IsSpriteOpaqueAt(sprite.spriteIndex, sprite.rect, sprite.border, point);
}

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
