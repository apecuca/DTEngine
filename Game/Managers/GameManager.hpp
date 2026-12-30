#pragma once;

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

using namespace DTEngine;

class GameManager : public Component
{
public:
    virtual ~GameManager();
    GameManager(GameObject& _gameObject);

    void Awake() override;
    void Update() override;
    void OnDestroy() override;

    float GetCoinTimer() const { return coinTimer; }
    Vector2 GetNearestCoinPos(Vector2 pos) const;
    int GetLiveCoinCount() const { return liveCoins.size(); }

    // Sent by the coin's InteractableObj when the player touches it
    void OnCoinCollected(GameObject& coin);

private:
    void SpawnCoin();
    void ResetCoinTimer();

private:
    float coinTimer = 0.0f;
    float coinBaseTime = 40.0f;
    float coinTimeOffset = 7.5f;

    std::vector<EntityHandle<GameObject>> liveCoins;

public:
    static EntityHandle<GameManager> instance;
};