#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

#include <cstddef>
#include <deque>

class PlayerMovement;

enum class PlayerState {
    None,
    Idle,
    Strolling,
    Seeking
};

inline const char* StateToString(PlayerState state)
{
    switch (state) {
        case PlayerState::None:         return "None";
        case PlayerState::Idle:         return "Idle";
        case PlayerState::Strolling:    return "Strolling";
        case PlayerState::Seeking:      return "Seeking";
        default:                        return "Unknown";
    }
}

using namespace DTEngine;

class PlayerBrain : public Component
{
public:
    virtual ~PlayerBrain();
    PlayerBrain(GameObject& _gameObject);

    void Awake() override;
    void Start() override;
    void Update() override;

    PlayerState GetCurrentState() const { return currentState; }
    PlayerState GetNextState() const { return nextState; }
    float GetStateTimer() const { return stateTimer; }

private:
    // Exits the current state, enters next and plans the one after it
    void ChangeState(PlayerState next);

    // Per-state logic. UpdateState returns true once the state has finished
    void EnterState(PlayerState state);
    bool UpdateState(PlayerState state);
    void ExitState(PlayerState state);

    // Chooses nextState from the current one. Call again whenever the
    // context changes the plan, without leaving the current state
    void PlanNextState();

    // Random x inside the walkable range, at least minWalkDistance away
    float PickWalkTarget() const;

private:
    PlayerState currentState = PlayerState::None;
    PlayerState nextState = PlayerState::None;
    // Countdown for states with a duration (Idle)
    float stateTimer = 0.0f;

    // Previous states, oldest first
    std::deque<PlayerState> memory;
    static constexpr std::size_t MAX_MEMORY = 10;

    EntityHandle<PlayerMovement> p_movement;

    // Fixed camera: same reference the invisible ground is built from
    Vector2 screenBounds;

    // State controls
    float idleBaseDuration = 10.0f;
    float idleOffset = 2.5f;
    float minWalkDistance = 1.0f;
};
