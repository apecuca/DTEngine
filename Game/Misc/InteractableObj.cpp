#include "InteractableObj.hpp"

#include <DTEngine/WorldManager.hpp>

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
            WorldManager::Destroy(gameObject);
            break;

        default:
            break;
    }
}

void InteractableObj::OnDestroy()
{
    GameManager::instance->OnCoinDestroyed();
}