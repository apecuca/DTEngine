#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>
#include <DTEngine/Animator.hpp>
#include <DTEngine/Rigidbody.hpp>
#include <DTEngine/BoxCollider.hpp>
#include <DTEngine/GUIStyle.hpp>

#include <string_view>

#include "CameraFollow.hpp"

using namespace DTEngine;

class SuperComponent : public Component
{

public:
    virtual ~SuperComponent();
    SuperComponent(GameObject& _gameObject);

    void AddRandomObject(EntityHandle<GameObject> _obj);

    void Awake() override;

    void Start() override;

    void FixedUpdate() override;
    void Update() override;
    void LateUpdate() override;

    // Game HUD: health, stamina, money, dash cooldown, key hints and inventory
    void OnGUI() override;

    void OnCollisionEnter(Collision& col) override;
    void OnCollisionStay(Collision& col) override;
    void OnCollisionExit(Collision& col) override;

    void OnSensorEnter(Collision& col) override;
    void OnSensorStay(Collision& col) override;
    void OnSensorExit(Collision& col) override;

private:
    EntityHandle<Rigidbody> rb;
    EntityHandle<Transform> child;
    EntityHandle<CameraFollow> cam;
    EntityHandle<GameObject> randomObject;
    
    float moveSpeed = 4.0f;
    float jumpForce = 7.5f;

    float timer = 0.0f;
    bool grounded = false;

    float x = 0.0f;

    //
    // STATS (changed by gameplay and debug keys, shown by the HUD)
    //

    // Takes cost from the stamina and pauses its regeneration; false
    // (nothing taken) when there isn't enough
    bool SpendStamina(float cost);

    float hp = 100.0f;
    float maxHp = 100.0f;
    int money = 1250;

    float stamina = 100.0f;
    float maxStamina = 100.0f;
    float staminaRegenDelay = 0.0f;     // seconds left before it regenerates

    float dashTimer = 0.0f;             // seconds left of the current dash
    float dashCooldown = 0.0f;          // seconds left before the next one
    float facing = 1.0f;                // last horizontal direction (-1 or 1)

    static constexpr float JUMP_COST = 15.0f;
    static constexpr float DASH_COST = 30.0f;
    static constexpr float DASH_SPEED = 18.0f;
    static constexpr float DASH_DURATION = 0.15f;
    static constexpr float DASH_COOLDOWN = 1.5f;
    static constexpr float STAMINA_REGEN = 25.0f;           // per second
    static constexpr float STAMINA_REGEN_DELAY = 0.6f;
    static constexpr float DEBUG_HP_STEP = 15.0f;
    static constexpr int DEBUG_MONEY_STEP = 10;

    //
    // HUD
    //

    // Loads the UI sprites (once per run) and builds the HUD styles
    void BuildHudStyles();

    // One stat row (local to the current group): label on the left, then a
    // GUI::ProgressBar filled with fillColor and "value / max" centered on it
    void DrawBar(const Rect& row, float value, float maxValue, const Vector4& fillColor, std::string_view label);

    bool inventoryOpen = false;

    // Pointer over the HUD as last drawn (read in Update)
    bool pointerOverUI = false;

    // Seconds since start, for the low-health blink
    float hudTime = 0.0f;

    int buttonSprite = -1;

    Vector4 panelColor { 0.08f, 0.08f, 0.10f, 0.85f };

    GUIStyle hudTitle, rowLabel, centeredText, moneyStyle, tooltipStyle;
    GUIStyle spriteButton;
    GUIStyle hudBarTrack, hudBarFill, dashFill;

};