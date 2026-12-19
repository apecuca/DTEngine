#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

class PlayerMovement;

using namespace DTEngine;

class PlayerInput : public Component
{

public:
    virtual ~PlayerInput();
    PlayerInput(GameObject& _gameObject);

    void Awake() override;
    void Update() override;

    bool GetShouldJump() const { return shouldJump; }
    float GetX() const { return x; }
    bool GetClickedPlayer() const { return clickedPlayer; }

private:
    void HandleInput();

public:
    static constexpr int playerSelectKey = DTK_MOUSER;

private:
    EntityHandle<PlayerMovement> p_movement;

    bool shouldJump = false;
    bool clickedPlayer = false;

    float x = 0.0f;
};