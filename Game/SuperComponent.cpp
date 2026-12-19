#include "SuperComponent.hpp"

#include <DTEngine/TimeManager.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/WorldManager.hpp>
#include <DTEngine/SpriteRenderer.hpp>
#include <DTEngine/InputManager.hpp>
#include <DTEngine/RenderingManager.hpp>
#include <DTEngine/PhysicsManager.hpp>
#include <DTEngine/Camera.hpp>
#include <DTEngine/GUI.hpp>
#include <DTEngine/GUILayout.hpp>

#include <DTEngine/Utils.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

using namespace DTEngine;

SuperComponent::~SuperComponent()
{
    //
}

SuperComponent::SuperComponent(GameObject& _gameObject) :
    Component(_gameObject)
{
    //
}

void SuperComponent::Awake()
{
    rb = gameObject.GetComponent<Rigidbody>();
}

void SuperComponent::Start()
{
    if (gameObject.transform->ChildCount() > 0) {
        child = gameObject.transform->ChildAt(0);
    }

    cam = Camera::main->gameObject.GetComponent<CameraFollow>();

    BuildHudStyles();
}

void SuperComponent::FixedUpdate()
{
    //
}

void SuperComponent::Update()
{
    //
    // VARIABLES
    //

    x = 0.0f;

    const float deltaTime = TimeManager::GetDeltaTime();
    hudTime += deltaTime;
    dashCooldown = std::max(0.0f, dashCooldown - deltaTime);

    // Stamina regenerates only after a short pause in spending it
    if (staminaRegenDelay > 0.0f)
        staminaRegenDelay -= deltaTime;
    else
        stamina = std::min(maxStamina, stamina + STAMINA_REGEN * deltaTime);

    // The HUD as last drawn: clicks on it shouldn't also act on the world
    pointerOverUI = GUI::IsPointerOverUI();

    std::vector<RaycastHit> hit;
    Vector2 feetPosition = gameObject.transform->GetPosition();
    feetPosition.y -= 0.55f;
    grounded = PhysicsManager::OverlapBox(feetPosition, Vector2(1.0f, 0.1f),
        PhysicsManager::GetLayerMask({ "Ground" }), hit);

    //
    // CAMERA
    //

    if (InputManager::GetKeyDown(DTK_NUMPAD0)) {
        if (Camera::main)
            WorldManager::Destroy(Camera::main->gameObject);
        else {
            auto newCam = WorldManager::Instantiate();
            newCam->AddComponent<Camera>();
            cam = newCam->AddComponent<CameraFollow>();
        }
    }
    else if (cam && child) {
        if (InputManager::GetKeyDown(DTK_NUMPAD1)) {
            cam->SetTarget(gameObject.transform);
        }
        else if (InputManager::GetKeyDown(DTK_NUMPAD2)) {
            cam->SetTarget(nullptr);
        }
        else if (InputManager::GetKeyDown(DTK_NUMPAD3)) {
            cam->SetTarget(child);
        }
    }
    

    //
    // WORLD
    //

    if (InputManager::GetKeyDown(DTK_ALPHA1))
        WorldManager::LoadWorld(0);

    if (InputManager::GetKeyDown(DTK_ALPHA2))
        WorldManager::LoadWorld(1);

    //
    // OBJECT PERMANENCE
    //

    if (InputManager::GetKeyDown(DTK_O) && randomObject) {
        auto c = randomObject->GetComponent<Rigidbody>();
        c->enabled = !c->enabled;
        //randomObject->active = !randomObject->active;
    }

    if (InputManager::GetKeyDown(DTK_C) && child) {
        if (gameObject.transform->ChildCount() == 0)
            child->SetParent(gameObject.transform);
        else
            child->SetParent(nullptr);
    }

    if (InputManager::GetKey(DTK_LCTRL) && child && !pointerOverUI) {
        child->SetPosition(Camera::main->ScreenToWorldPoint(InputManager::GetMousePosition()));
    }

    //
    // STATS AND HUD (debug keys)
    //

    if (InputManager::GetKeyDown(DTK_H))
        hp = std::clamp(hp - DEBUG_HP_STEP, 0.0f, maxHp);

    if (InputManager::GetKeyDown(DTK_J))
        hp = std::clamp(hp + DEBUG_HP_STEP, 0.0f, maxHp);

    if (InputManager::GetKeyDown(DTK_M))
        money += DEBUG_MONEY_STEP;

    if (InputManager::GetKeyDown(DTK_I))
        inventoryOpen = !inventoryOpen;

    //
    // MOVEMENT
    //

    if (InputManager::GetKey(DTK_RIGHT)) x += 1.0f;
    if (InputManager::GetKey(DTK_LEFT)) x -= 1.0f;

    if (x != 0.0f)
        facing = x > 0.0f ? 1.0f : -1.0f;

    // On the press only: holding it would pay the stamina again on every
    // frame the feet still touch the ground
    if (InputManager::GetKeyDown(DTK_SPACE) && grounded && SpendStamina(JUMP_COST))
        rb->linearVelocity.y = jumpForce;

    if (InputManager::GetKeyDown(DTK_LSHIFT) && dashCooldown <= 0.0f && dashTimer <= 0.0f
        && SpendStamina(DASH_COST)) {
        dashTimer = DASH_DURATION;
        dashCooldown = DASH_COOLDOWN;
    }

    // The dash overrides the normal movement while it lasts
    if (dashTimer > 0.0f) {
        dashTimer -= deltaTime;
        rb->linearVelocity = Vector2(facing * DASH_SPEED, 0.0f);
    }
    else {
        rb->linearVelocity.x = x * moveSpeed;
    }
}

bool SuperComponent::SpendStamina(float cost)
{
    if (stamina < cost)
        return false;

    stamina -= cost;
    staminaRegenDelay = STAMINA_REGEN_DELAY;
    return true;
}

void SuperComponent::LateUpdate()
{
    //
}

//
// HUD
//

namespace
{

// Inventory contents (visual only): name shown in the slot and its tooltip.
// Empty slots have no name
struct InventoryItem
{
    const char* name;
    const char* tooltip;
};

constexpr int INVENTORY_COLUMNS = 5;
constexpr int INVENTORY_ROWS = 4;

const InventoryItem INVENTORY[INVENTORY_COLUMNS * INVENTORY_ROWS] = {
    { "Arco",     "Arco simples: ataque à distância" },
    { "Poção\nx3", "Poção de vida: recupera 25 de vida" },
    { "Chave",    "Chave enferrujada: abre a porta do porão" },
    { "Mapa",     "Mapa da região: mostra os arredores" },
    { "",         nullptr },
    { "Pão\nx2",  "Pão: recupera 10 de stamina" },
    { "Gema\nx5", "Gema azul: vale 50 moedas cada" },
    { "Elmo",     "Elmo de ferro: +5 de defesa" },
};

// "1.2" style text
std::string FormatSeconds(float seconds)
{
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%.1fs", seconds);
    return buffer;
}

}

void SuperComponent::OnGUI()
{
    using namespace DTEngine::GUILiterals;

    //
    // STATUS: health and stamina bars, upper-left corner
    //

    GUI::BeginGroup(GUI::Anchored(Anchor::UpperLeft, 340, 96, { 20, 20 }));
    GUI::Image(GUI::Anchored(Anchor::UpperLeft, 100_pct, 100_pct), panelColor);

    // Red to green with the health left; blinks below 30%
    const float hpRatio = maxHp > 0.0f ? hp / maxHp : 0.0f;
    const bool lowHealth = hpRatio < 0.3f;
    if (lowHealth)
        GUI::SetColor(Vector4(1.0f, 1.0f, 1.0f, 0.55f + 0.45f * std::sin(hudTime * 8.0f)));
    DrawBar({ 12, 14, 316, 28 }, hp, maxHp, Vector4(1.0f - hpRatio, 0.25f + 0.6f * hpRatio, 0.2f, 1.0f), "Vida");
    GUI::SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    // Faded while there isn't enough for a dash
    const float staminaAlpha = stamina >= DASH_COST ? 1.0f : 0.45f;
    DrawBar({ 12, 54, 316, 28 }, stamina, maxStamina, Vector4(0.95f, 0.8f, 0.2f, staminaAlpha), "Stamina");
    GUI::EndGroup();

    //
    // MONEY: a badge that fits its text, upper-right corner
    //

    const std::string moneyText = std::to_string(money);
    const Vector2 moneySize = GUI::CalcSize(moneyText, moneyStyle);
    const float iconSide = moneySize.y - 14.0f;

    const Rect badge = GUI::Anchored(Anchor::UpperRight, moneySize.x + iconSide + 10.0f, moneySize.y, { -20, 20 });
    GUI::Image(badge, panelColor);
    GUI::Image({ badge.x + 10.0f, badge.y + (badge.height - iconSide) * 0.5f, iconSide, iconSide },
               Vector4(1.0f, 0.78f, 0.15f, 1.0f));     // no sprite: a gold square
    GUI::Label({ badge.x + 10.0f + iconSide, badge.y, moneySize.x, moneySize.y }, moneyText, moneyStyle);

    //
    // DASH COOLDOWN: lower center. A curtain over the remaining fraction,
    // clipped by the group, drops as the cooldown runs out
    //

    const bool dashReady = dashCooldown <= 0.0f;
    const bool enoughStamina = stamina >= DASH_COST;

    // Green when ready, gray while cooling down, reddish without stamina
    if (!enoughStamina)
        GUI::SetColor(Vector4(1.0f, 0.45f, 0.45f, 1.0f));
    else if (dashReady)
        GUI::SetColor(Vector4(0.6f, 1.0f, 0.6f, 1.0f));
    else
        GUI::SetColor(Vector4(0.65f, 0.65f, 0.65f, 1.0f));

    GUI::BeginGroup(GUI::Anchored(Anchor::LowerCenter, 72, 72, { 0, -46 }));
    GUI::Image(GUI::Anchored(Anchor::UpperLeft, 100_pct, 100_pct), buttonSprite);
    if (!dashReady) {
        const float remaining = dashCooldown / DASH_COOLDOWN;
        GUI::Image(GUI::Anchored(Anchor::LowerCenter, 100_pct, Pct(remaining * 100.0f)), Vector4(0.0f, 0.0f, 0.0f, 0.6f));
    }
    GUIStyle dashText = centeredText;
    dashText.fontSize = 20.0f;
    GUI::Label(GUI::Anchored(Anchor::UpperLeft, 100_pct, 100_pct),
               dashReady ? "DASH" : FormatSeconds(dashCooldown), dashText);
    GUI::EndGroup();
    GUI::SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

    // Recharge bar under it: inverted (min > max), so it fills as the cooldown runs out
    GUI::ProgressBar(GUI::Anchored(Anchor::LowerCenter, 72, 8, { 0, -32 }), dashCooldown, DASH_COOLDOWN, 0.0f,
                     hudBarTrack, dashFill);

    GUI::Label(GUI::Anchored(Anchor::LowerCenter, 72, 24, { 0, -6 }), "Shift", centeredText);

    //
    // KEY HINTS: lower-left corner. GUILayout without an area: the layout
    // starts at the group's corner
    //

    GUI::BeginGroup(GUI::Anchored(Anchor::LowerLeft, 260, 215, { 20, -20 }));
    GUI::Image(GUI::Anchored(Anchor::UpperLeft, 100_pct, 100_pct), panelColor);
    GUILayout::BeginHorizontal();
    GUILayout::Space(10);
    GUILayout::BeginVertical();
    GUILayout::Space(6);
    GUILayout::Label("Setas: mover");
    GUILayout::Label("Espaço: pular (" + std::to_string((int)JUMP_COST) + ")");
    GUILayout::Label("Shift: dash (" + std::to_string((int)DASH_COST) + ")");
    GUILayout::Label(inventoryOpen ? "I: fechar inventário" : "I: abrir inventário");
    GUILayout::Label("H / J: dano / cura");
    GUILayout::Label("M: +" + std::to_string(DEBUG_MONEY_STEP) + " moedas");
    GUILayout::EndVertical();
    GUILayout::EndHorizontal();
    GUI::EndGroup();

    //
    // INVENTORY (visual only): centered window, drawn over everything else
    //

    if (!inventoryOpen)
        return;

    // A bit more air between the slots than the skin's default, only here
    GUISkin& skin = GUI::GetSkin();
    const float savedSpacing = skin.layoutSpacing;
    skin.layoutSpacing = 6.0f;

    const Rect window = GUI::Anchored(Anchor::MiddleCenter, 380, 400);
    GUI::Image(window, panelColor);

    int hoveredSlot = -1;

    GUILayout::BeginArea(window);
    GUILayout::BeginHorizontal();
    GUILayout::Space(16);
    GUILayout::BeginVertical({ .width = 92_pct });
    GUILayout::Space(12);
    GUILayout::Label("Inventário", hudTitle);

    for (int row = 0; row < INVENTORY_ROWS; row++) {
        GUILayout::BeginHorizontal();
        for (int column = 0; column < INVENTORY_COLUMNS; column++) {
            const int slot = row * INVENTORY_COLUMNS + column;
            const InventoryItem& item = INVENTORY[slot];

            // Every slot has the id "slot"; PushID tells them apart
            GUI::PushID(slot);
            GUILayout::Button(item.name ? item.name : "", spriteButton, [] {},
                              { .width = 64, .height = 64, .id = "slot" });
            if (GUI::IsItemHovered() && item.tooltip)
                hoveredSlot = slot;
            GUI::PopID();
        }
        GUILayout::EndHorizontal();
    }

    GUILayout::BeginHorizontal();
    GUILayout::Label("Moedas: " + moneyText, rowLabel, { .height = 40 });
    GUILayout::Button("Fechar", spriteButton, [&] { inventoryOpen = false; }, { .width = 35_pct, .height = 40 });
    GUILayout::EndHorizontal();

    GUILayout::EndVertical();
    GUILayout::EndHorizontal();
    GUILayout::EndArea();

    skin.layoutSpacing = savedSpacing;

    // After the area, so it isn't clipped by it; off the mouse, so it doesn't
    // cover the slot it describes
    if (hoveredSlot >= 0) {
        const char* tooltip = INVENTORY[hoveredSlot].tooltip;
        const Vector2 mouse = InputManager::GetMousePosition();
        const Vector2 size = GUI::CalcSize(tooltip, tooltipStyle);
        const Rect tip { mouse.x + 16.0f, mouse.y + 16.0f, size.x, size.y };

        GUI::Image(tip, Vector4(0.02f, 0.02f, 0.03f, 0.95f));
        GUI::Label(tip, tooltip, tooltipStyle);
    }
}

void SuperComponent::DrawBar(const Rect& row, float value, float maxValue, const Vector4& fillColor,
                             std::string_view label)
{
    const float labelWidth = 78.0f;
    GUI::Label({ row.x, row.y, labelWidth, row.height }, label, rowLabel);

    // The fill color changes with the value, so the style is a per-call copy
    const Rect bar { row.x + labelWidth, row.y, row.width - labelWidth, row.height };
    GUIStyle fill = hudBarFill;
    fill.normal = fillColor;
    GUI::ProgressBar(bar, value, 0.0f, maxValue, hudBarTrack, fill);

    // ProgressBar has no text: a Label over it
    GUI::Label(bar, std::to_string((int)std::lround(value)) + " / " + std::to_string((int)std::lround(maxValue)),
               centeredText);
}

void SuperComponent::BuildHudStyles()
{
    // Once per run: LoadWorld recreates this component, and sprites are never unloaded
    struct HudSprites { int button, buttonHover, buttonActive; };
    static const HudSprites sprites {
        RenderingManager::LoadSprite("ui/button.png", 100.0f),
        RenderingManager::LoadSprite("ui/button_hover.png", 100.0f),
        RenderingManager::LoadSprite("ui/button_active.png", 100.0f)
    };

    buttonSprite = sprites.button;

    // Sprite per state, 9-sliced: slots and the close button
    spriteButton = GUIStyle {
        .normalSprite = sprites.button,
        .hoverSprite = sprites.buttonHover,
        .activeSprite = sprites.buttonActive,
        .border = { 12, 12, 12, 12 }
    };

    // Same font everywhere; titles and the money only ask for a bigger fontSize
    hudTitle = GUIStyle { .fontSize = 26.0f, .textColor = { 1.0f, 0.85f, 0.35f, 1.0f }, .alignment = TextAnchor::UpperLeft,
                          .padding = 2.0f };
    rowLabel = GUIStyle { .alignment = TextAnchor::MiddleLeft, .padding = 2.0f };
    centeredText = GUIStyle { .alignment = TextAnchor::MiddleCenter, .padding = 2.0f };
    moneyStyle = GUIStyle { .fontSize = 24.0f, .textColor = { 1.0f, 0.85f, 0.35f, 1.0f }, .alignment = TextAnchor::MiddleLeft,
                            .padding = 7.0f };
    tooltipStyle = GUIStyle { .alignment = TextAnchor::MiddleLeft, .padding = 6.0f };

    // Bars: a dark track whose 2 px padding frames the fill; the fill color comes per bar
    hudBarTrack = GUIStyle { .normal = { 0.02f, 0.02f, 0.03f, 0.9f }, .padding = 2.0f };
    hudBarFill = GUIStyle {};
    dashFill = GUIStyle { .normal = { 0.55f, 0.85f, 1.0f, 1.0f } };
}

void SuperComponent::AddRandomObject(EntityHandle<GameObject> _obj)
{
    randomObject = _obj;
}


void SuperComponent::OnCollisionEnter(Collision& col)
{
    //
}

void SuperComponent::OnCollisionStay(Collision& col)
{
    //
}

void SuperComponent::OnCollisionExit(Collision& col)
{
    //
}

void SuperComponent::OnSensorEnter(Collision& col)
{
    //
}

void SuperComponent::OnSensorStay(Collision& col)
{
    //
}

void SuperComponent::OnSensorExit(Collision& col)
{
    //
}