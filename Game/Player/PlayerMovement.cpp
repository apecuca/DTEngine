#include "PlayerMovement.hpp"

#include <DTEngine/GameObject.hpp>
#include <DTEngine/PhysicsManager.hpp>
#include <DTEngine/Rigidbody.hpp>

#include "PlayerInput.hpp"

PlayerMovement::~PlayerMovement()
{
    //
}

PlayerMovement::PlayerMovement(GameObject& _gameObject) :
    Component(_gameObject)
{
    //
}

void PlayerMovement::Awake()
{
    rb = gameObject.GetComponent<Rigidbody>();
    p_input = gameObject.GetComponent<PlayerInput>();
}

void PlayerMovement::Update()
{
    Vector2 feetPosition = gameObject.transform->GetPosition();
    feetPosition.y -= 0.55f;
    grounded = PhysicsManager::OverlapBox(feetPosition, Vector2(1.0f, 0.1f),
        PhysicsManager::GetLayerMask({ "Ground" }));

    //HandleMovement();
}

void PlayerMovement::HandleMovement()
{
    rb->linearVelocity.x = p_input->GetX() * moveSpeed;
    if (p_input->GetShouldJump())
        rb->linearVelocity.y = jumpForce;
}