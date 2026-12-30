#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

using namespace DTEngine;

class PlayerAnimation : public Component
{
public:
    virtual ~PlayerAnimation();
    PlayerAnimation(GameObject& _gameObject);
};