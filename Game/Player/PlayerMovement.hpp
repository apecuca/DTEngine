#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

namespace DTEngine {
    class Rigidbody;
}

class PlayerInput;

using namespace DTEngine;

class PlayerMovement : public Component
{
public:
    virtual ~PlayerMovement();
    PlayerMovement(GameObject& _gameObject);

    void Awake() override;
    void Update() override;

    bool GetGrounded() const { return grounded; }

    void Move(Vector2 _pos);
    bool ReachedPosition() const { return reachedPosition; }

    // Stops horizontal movement and cancels the current target
    void StopHMovement();

private:
    void HandleMovement();

private:
    EntityHandle<Rigidbody> rb;

    float moveSpeed = 4.0f;
    float jumpForce = 7.5f;

    bool grounded = false;

    Vector2 targetPosition;
    // No target until Move is called
    bool reachedPosition = true;
    const float tolerance = 0.1f;
};