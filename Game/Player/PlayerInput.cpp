#include "PlayerInput.hpp"

#include <DTEngine/InputManager.hpp>
#include <DTEngine/PhysicsManager.hpp>
#include <DTEngine/Camera.hpp>

#include "PlayerMovement.hpp"

#include <iostream>

LayerMask playerLayer;

PlayerInput::~PlayerInput() 
{
    //
}

PlayerInput::PlayerInput(GameObject& _gameObject)
    : Component(_gameObject) 
{
    //
}

void PlayerInput::Awake()
{
    playerLayer = PhysicsManager::GetLayerMask({ "Player" });
}

void PlayerInput::Update()
{
    HandleInput();
}

void PlayerInput::HandleInput()
{
    clickedPlayer = false;

    if (InputManager::GetMouseButtonDown(PlayerInput::playerSelectKey)) {
        Vector2 mousePos = Camera::main->ScreenToWorldPoint(InputManager::GetMousePosition());
        if (PhysicsManager::OverlapBox(mousePos, Vector2(0.5f, 0.5f), playerLayer)) {
            clickedPlayer = true;
        }
    }
}