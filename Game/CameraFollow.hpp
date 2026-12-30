#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>
#include <DTEngine/Utils.hpp>

using namespace DTEngine;

class CameraFollow : public Component
{

public:
    virtual ~CameraFollow();
    CameraFollow(GameObject& _gameObject);

    void Update() override;
    void FixedUpdate() override;

    void SetTarget(EntityHandle<Transform> target);
    void SetOffset(Vector2 _offset);

private:
    EntityHandle<Transform> followTarget;

    Vector2 offset;
};