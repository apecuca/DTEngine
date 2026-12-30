#include "InteractableObj.hpp"

#include <DTEngine/BoxCollider.hpp>

#include "../Managers/GameManager.hpp"

InteractableObj::~InteractableObj()
{
    //
}

InteractableObj::InteractableObj(GameObject& _gameObject) :
    Component(_gameObject)
{

}

void InteractableObj::Interact()
{
    switch (type) {
        case COIN:
            // The GameManager owns the coin list, so it destroys the coin
            GameManager::instance->OnCoinCollected(gameObject);
            break;

        default:
            break;
    }
}

void InteractableObj::OnSensorEnter(Collision& collision)
{
    // a/b are fixed per contact, not per receiver: check both sides.
    // The sensor also touches the ground and other coins
    if (collision.a.gameObject.CompareTag("Player") ||
        collision.b.gameObject.CompareTag("Player"))
        Interact();
}
