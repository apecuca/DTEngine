#include "GameManager.hpp"

#include <DTEngine/TimeManager.hpp>
#include <DTEngine/WorldManager.hpp>
#include <DTEngine/BoxCollider.hpp>
#include <DTEngine/SpriteRenderer.hpp>
#include <DTEngine/Rigidbody.hpp>
#include <DTEngine/Camera.hpp>
#include <DTEngine/ScreenManager.hpp>
#include <DTEngine/InputManager.hpp>

#include "../Misc/InteractableObj.hpp"

#include <iostream>
#include <stdexcept>

EntityHandle<GameManager> GameManager::instance;

GameManager::~GameManager()
{
    //
}

GameManager::GameManager(GameObject& _gameObject) :
    Component(_gameObject)
{
    //
}

void GameManager::Awake()
{
    if (instance) {
        throw std::runtime_error("GameManager duplicate found");
    }

    instance = gameObject.GetComponent<GameManager>();

    ResetCoinTimer();
}

void GameManager::Update()
{
    if (InputManager::GetKeyDown(DTK_C)) {
        coinTimer = 0.0f;
    }

    coinTimer -= TimeManager::GetDeltaTime();
    if (coinTimer <= 0.0f) {
        SpawnCoin();
        ResetCoinTimer();
    }
}

void GameManager::OnDestroy()
{
    // OnDestroy runs after this component was marked, so an instance that
    // points to us is already invalid. If instance is still valid, it's
    // another live GameManager and stays where it is
    if (!instance)
        instance = nullptr;
}

void GameManager::SpawnCoin()
{
    auto coin = WorldManager::Instantiate("Coin");
    coin->SetLayer("IgnorePlayer");
    coin->SetTag("Interactable");
    coin->AddComponent<InteractableObj>();

    // Physics
    auto cRb = coin->AddComponent<Rigidbody>();
    auto cBc = coin->AddComponent<BoxCollider>();
    cBc->bounciness = DTMath::Random(0.2f, 0.8f);
    
    // Visual
    auto cVisual = WorldManager::Instantiate("Visual");
    cVisual->transform->SetParent(coin->transform);
    auto cSpr = cVisual->AddComponent<SpriteRenderer>();
    cSpr->color = Vector4(1.0f, 0.843f, 0.0f, 1.0f);

    // Interactable
    auto intObj = WorldManager::Instantiate("Interactable");
    intObj->SetLayer("Interactable");
    intObj->transform->SetParent(coin->transform);
    auto iBc = intObj->AddComponent<BoxCollider>();
    iBc->sensor = true;

    // Position last: SetParent keeps the child's world position, so a child
    // parented after the coin moved would stay behind at the origin
    Vector2 bounds = Camera::main->ScreenToWorldPoint(Vector2(ScreenManager::GetScreenWidth(), 0.0f));
    bounds.x -= bounds.x / 8;
    Vector2 pos = Vector2(DTMath::Random(-bounds.x, bounds.x), bounds.y);
    coin->transform->SetPosition(pos);

    liveCoins.emplace_back(coin);
}

Vector2 GameManager::GetNearestCoinPos(Vector2 pos) const
{
    if (liveCoins.empty())
        return Vector2();

    float dist = std::numeric_limits<float>::max();
    auto handle = EntityHandle<GameObject>();
    for (const auto c : liveCoins) {
        float cDist = std::abs(c->transform->GetPosition().x - pos.x);
        if (cDist >= dist) 
            continue;
            
        dist = cDist;
        handle = c;
    }

    if (handle) 
        return handle->transform->GetPosition();
    else 
        throw std::runtime_error("Couldn't find closest coin");
}

void GameManager::OnCoinCollected(GameObject& coin)
{
    std::cout << "Coin!" << std::endl;

    // Removed before Destroy: after it Get() returns nullptr, and
    // EntityHandle's operator== (which compares Get()) can't find the coin
    std::erase_if(liveCoins, [&coin](const EntityHandle<GameObject>& c) { return c.Get() == &coin; });
    WorldManager::Destroy(coin);
}

void GameManager::ResetCoinTimer()
{
    coinTimer = coinBaseTime + DTMath::Random(-coinTimeOffset, coinTimeOffset);
}