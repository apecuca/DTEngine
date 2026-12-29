#include "PlayerBrain.hpp"

#include <DTEngine/Camera.hpp>
#include <DTEngine/ScreenManager.hpp>
#include <DTEngine/TimeManager.hpp>
#include <DTEngine/BoxCollider.hpp>

#include "PlayerMovement.hpp"
#include "../Managers/GameManager.hpp"
#include "../Misc/InteractableObj.hpp"

#include <iostream>

PlayerBrain::~PlayerBrain()
{
    //
}

PlayerBrain::PlayerBrain(GameObject& _gameObject) :
    Component(_gameObject)
{
    //
}

void PlayerBrain::Awake()
{
    p_movement = gameObject.GetComponent<PlayerMovement>();

    screenBounds = Camera::main->ScreenToWorldPoint(ScreenManager::GetScreenSize());
}

void PlayerBrain::Start()
{
    // In Start, not Awake: PlayerMovement is added after this component,
    // so its Rigidbody handle only exists once every Awake has run
    ChangeState(PlayerState::Idle);
}

void PlayerBrain::Update()
{
    if (UpdateState(currentState))
        ChangeState(nextState);
}

void PlayerBrain::ChangeState(PlayerState next)
{
    ExitState(currentState);

    if (currentState != PlayerState::None) {
        memory.push_back(currentState);
        if (memory.size() > MAX_MEMORY)
            memory.pop_front();
    }

    currentState = next;
    EnterState(next);
    PlanNextState();
}

void PlayerBrain::EnterState(PlayerState state)
{
    switch (state) {
        case PlayerState::Idle:
            stateTimer = DTMath::Random(idleBaseDuration - idleOffset, idleBaseDuration + idleOffset);
            break;

        case PlayerState::Walking:
            p_movement->Move(Vector2(PickWalkTarget(), 0.0f));
            break;

        default:
            break;
    }
}

bool PlayerBrain::UpdateState(PlayerState state)
{
    switch (state) {
        case PlayerState::Idle:
            stateTimer -= TimeManager::GetDeltaTime();
            return stateTimer <= 0.0f;

        case PlayerState::Walking:
            return p_movement->ReachedPosition();

        default:
            return false;
    }
}

void PlayerBrain::ExitState(PlayerState state)
{
    switch (state) {
        case PlayerState::Idle:
            if (GameManager::instance->GetLiveCoinCount() >= 1) {
                std::cout <<
                    "Closest coin: " <<
                    GameManager::instance->GetNearestCoinPos(gameObject.transform->GetPosition()).x <<
                    std::endl;
            }
            break;

        case PlayerState::Walking:
            // Leaving early (any future interruption) must cancel the target
            p_movement->StopHMovement();
            break;

        default:
            break;
    }
}

void PlayerBrain::PlanNextState()
{
    switch (currentState) {
        case PlayerState::Idle:
            nextState = PlayerState::Walking;
            break;

        case PlayerState::Walking:
            nextState = PlayerState::Idle;
            break;

        default:
            // Never leave the FSM without a plan
            nextState = PlayerState::Idle;
            break;
    }
}

float PlayerBrain::PickWalkTarget() const
{
    const float minX = -screenBounds.x + (screenBounds.x / 8);
    const float maxX = screenBounds.x - (screenBounds.x / 8);
    const float playerX = gameObject.transform->GetPosition().x;

    constexpr int MAX_ATTEMPTS = 8;
    for (int i = 0; i < MAX_ATTEMPTS; i++) {
        float target = DTMath::Random(minX, maxX);
        if (DTMath::Distance(target, playerX) >= minWalkDistance)
            return target;
    }

    // Unlucky draws: fall back to the farthest edge of the range
    return DTMath::Distance(minX, playerX) > DTMath::Distance(maxX, playerX) ? minX : maxX;
}


void PlayerBrain::OnSensorEnter(Collision& collision)
{
    if (collision.b.gameObject.CompareTag("Interactable")) {
        auto i = gameObject.GetComponent<InteractableObj>();
        if (i)
            i->Interact();
    }
}