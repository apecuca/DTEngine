#pragma once;

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

using namespace DTEngine;

enum InteractionTypes {
    COIN
};

class InteractableObj : public Component
{
public:
    virtual ~InteractableObj();
    InteractableObj(GameObject& _gameObject);

    void Interact();

    // Received from the sensor child too: dispatch walks up the hierarchy
    void OnSensorEnter(Collision& collision) override;

    void SetType(InteractionTypes _type) { type = _type; }
    InteractionTypes GetType() const { return type; }

private:
    InteractionTypes type = COIN;
};
