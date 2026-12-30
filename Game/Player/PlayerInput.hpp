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
    bool GetClickedPlayer() const { return clickedPlayer; }

private:
    void HandleInput();

public:
    static constexpr int playerSelectKey = DTK_MOUSER;

private:
    bool clickedPlayer = false;
};