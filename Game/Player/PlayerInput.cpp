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
    p_movement = gameObject.GetComponent<PlayerMovement>();
    playerLayer = PhysicsManager::GetLayerMask({ "Player" });
}

void PlayerInput::Update()
{
    HandleInput();
}

void PlayerInput::HandleInput()
{
    x = 0.0f;
    shouldJump = false;
    clickedPlayer = false;

    if (InputManager::GetKey(DTK_RIGHT)) x += 1.0f;
    if (InputManager::GetKey(DTK_LEFT)) x -= 1.0f;

    if (InputManager::GetKeyDown(DTK_SPACE) && p_movement->GetGrounded())
        shouldJump = true;

    if (InputManager::GetMouseButtonDown(PlayerInput::playerSelectKey)) {
        Vector2 mousePos = Camera::main->ScreenToWorldPoint(InputManager::GetMousePosition());
        if (PhysicsManager::OverlapBox(mousePos, Vector2(0.5f, 0.5f), playerLayer)) {
            clickedPlayer = true;
        }
    }
}