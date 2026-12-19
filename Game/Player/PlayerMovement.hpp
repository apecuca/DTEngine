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

private:
    void HandleMovement();

private:
    EntityHandle<Rigidbody> rb;
    EntityHandle<PlayerInput> p_input;

    float moveSpeed = 4.0f;
    float jumpForce = 7.5f;

    bool grounded = false;
};