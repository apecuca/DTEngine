#include "CameraFollow.hpp"

#include <DTEngine/Camera.hpp>
#include <DTEngine/InputManager.hpp>
#include <DTEngine/TimeManager.hpp>

#include <iostream>

using namespace DTEngine;

CameraFollow::~CameraFollow()
{
    //
}

CameraFollow::CameraFollow(GameObject& _gameObject) :
    Component(_gameObject)
{
    //
}

void CameraFollow::Update()
{
    auto rot = gameObject.transform->GetRotation();

    if (InputManager::GetKey(DTK_E))
        gameObject.transform->SetRotation(rot + (180.0f * TimeManager::GetDeltaTime()));
    if (InputManager::GetKey(DTK_Q))
        gameObject.transform->SetRotation(rot - (180.0f * TimeManager::GetDeltaTime()));
}

void CameraFollow::FixedUpdate()
{
    if (followTarget != nullptr) {
        auto targetPos = followTarget->GetPosition() + offset;
        targetPos.y = offset.y;

        gameObject.transform->SetPosition(
            DTMath::Lerp(
                gameObject.transform->GetPosition(),
                targetPos,
                10.0f * TimeManager::GetFixedTimeStep())
        );
    }
}

void CameraFollow::SetTarget(EntityHandle<Transform> target)
{
    followTarget = target;
}

void CameraFollow::SetOffset(Vector2 _offset)
{
    offset = _offset;
}