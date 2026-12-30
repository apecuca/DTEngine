#include "PlayerMovement.hpp"

#include <DTEngine/GameObject.hpp>
#include <DTEngine/PhysicsManager.hpp>
#include <DTEngine/Rigidbody.hpp>

#include "PlayerInput.hpp"

#include <cmath>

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
}

void PlayerMovement::Update()
{
    Vector2 feetPosition = gameObject.transform->GetPosition();
    feetPosition.y -= 0.55f;
    grounded = PhysicsManager::OverlapBox(feetPosition, Vector2(1.0f, 0.1f),
        PhysicsManager::GetLayerMask({ "Ground" }));

    HandleMovement();
}

void PlayerMovement::HandleMovement()
{
    if (reachedPosition)
        return;

    float dx = targetPosition.x - gameObject.transform->GetPosition().x;

    // Only reports the arrival and stops steering: stopping is the Brain's call
    if (std::fabs(dx) <= tolerance) {
        reachedPosition = true;
        return;
    }

    rb->linearVelocity.x = (dx > 0.0f ? 1.0f : -1.0f) * moveSpeed;
}

void PlayerMovement::Move(Vector2 _pos)
{
    targetPosition = _pos;
    reachedPosition = false;
}

void PlayerMovement::StopHMovement()
{
    rb->linearVelocity.x = 0.0f;
    reachedPosition = true;
}