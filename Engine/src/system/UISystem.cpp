#include "system/UISystem.hpp"

#include "ui/Font.hpp"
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

    inGUIPhase = true;
}

void UISystem::EndFrame()
{
    inGUIPhase = false;

    context.EndFrame();

    // IsPointerOverUI in the next frame's Update must see this frame's UI
    lastFrameSolidRects = solidRects;
    lastFrameSolidSprites = solidSprites;
}

void UISystem::Render()
{
    renderer->Render(drawList, windowSize);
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

    lastFrameSolidRects.clear();
    lastFrameSolidSprites.clear();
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

void UISystem::Box(const Rect& rect, std::string_view text)
{
    // A box on top of a widget hides it from the mouse, like it hides it
    // from the eye; panels drawn before their widgets don't get in the way
    if (IsMouseOver(rect))
        context.SetHoverCandidate(GUIContext::BLOCKING_ID);

    drawList.AddRectFilled(rect, skin.box.normal);
    DrawStyledText(rect, text, skin.box);
    AddSolidRect(rect);
}

void UISystem::Label(const Rect& rect, std::string_view text)
{
    // Pure decoration: text floating over the desktop must not eat clicks
    DrawStyledText(rect, text, skin.label);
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

    // Built before the hit-test below needs it (only the first time)
    GetAlphaMask(spriteIndex);

    // Blocks the widgets under it like a Box, but only on the opaque pixels of
    // its texture. The tint's alpha doesn't count: an invisible sprite still blocks
    if (IsMouseOver(rect) && IsSpriteOpaqueAt(spriteIndex, rect, mouse.position))
        context.SetHoverCandidate(GUIContext::BLOCKING_ID);

    // stb_image loads images flipped (texture row 0 is the image's bottom),
    // so the top of the rect samples v = 1
    const Vector2 uvTopLeft(0.0f, 1.0f);
    const Vector2 uvBottomRight(1.0f, 0.0f);
    drawList.AddImage(sprite.texId, rect, uvTopLeft, uvBottomRight, tint);

    // Solid where opaque: the same quad goes to the stamp of the solid FBO,
    // under the same clip, and is kept for IsPointerOverUI
    const Rect& clip = drawList.GetCurrentClip();
    solidSpriteList.PushClipRect(clip);
    solidSpriteList.AddImage(sprite.texId, rect, uvTopLeft, uvBottomRight,
                             Vector4(1.0f, 1.0f, 1.0f, 1.0f));
    solidSpriteList.PopClipRect();

    solidSprites.push_back(SolidSprite{ spriteIndex, rect, clip });
}

bool UISystem::ButtonBehavior(const Rect& rect, std::string_view text, std::string_view explicitId)
{
    GUIID id = ResolveID(text, explicitId);

    // Hover is resolved one frame late so the topmost widget wins (see GUIContext)
    bool over = IsMouseOver(rect);
    if (over)
        context.SetHoverCandidate(id);
    bool hovered = over && context.IsHot(id);

    bool held = context.GetActive() == id;
    if (held)
        context.KeepActiveAlive(id);

    // Down before up: a press and release within the same frame still clicks
    if (hovered && mouse.down) {
        context.SetActive(id);
        held = true;
    }

    // Releasing outside the button cancels the click
    bool pressed = false;
    if (held && mouse.up) {
        pressed = hovered;
        context.ClearActive();
    }

    const GUIStyle& style = skin.button;
    const Vector4& color = (held && hovered) ? style.active : hovered ? style.hover : style.normal;

    drawList.AddRectFilled(rect, color);
    DrawStyledText(rect, text, style);
    AddSolidRect(rect);

    return pressed;
}

//
// HELPERS
//

GUIID UISystem::ResolveID(std::string_view text, std::string_view explicitId)
{
    std::string_view key = explicitId.empty() ? text : explicitId;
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

    drawList.AddText(ResolveFont(style.font), inner, text, style.textColor, style.alignment);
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

Vector2 UISystem::CalcSize(std::string_view text, const GUIStyle& style)
{
    Vector2 size = ResolveFont(style.font).CalcTextSize(text);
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

bool UISystem::IsSpriteOpaqueAt(int spriteIndex, const Rect& rect, const Vector2& point) const
{
    auto it = alphaMasks.find(spriteIndex);
    if (it == alphaMasks.end() || it->second.alpha.empty() || rect.width <= 0.0f || rect.height <= 0.0f)
        return false;

    const AlphaMask& mask = it->second;

    // Same math as ui_solid.frag: the UV under the point, then the unfiltered
    // texel. v is flipped because texture row 0 is the image's bottom
    float u = (point.x - rect.x) / rect.width;
    float v = 1.0f - (point.y - rect.y) / rect.height;

    int texelX = std::clamp((int)std::floor(u * mask.width), 0, mask.width - 1);
    int texelY = std::clamp((int)std::floor(v * mask.height), 0, mask.height - 1);

    float alpha = mask.alpha[(std::size_t)texelY * mask.width + texelX] / 255.0f;
    return alpha > SOLID_ALPHA_THRESHOLD;
}

bool UISystem::IsOverSolidSprite(const SolidSprite& sprite, const Vector2& point) const
{
    return sprite.clip.Contains(point) && sprite.rect.Contains(point)
        && IsSpriteOpaqueAt(sprite.spriteIndex, sprite.rect, point);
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
