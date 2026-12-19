#include "Game.hpp"

#include <DTEngine/World.hpp>
#include <DTEngine/Component.hpp>
#include <DTEngine/SpriteRenderer.hpp>
#include <DTEngine/WorldManager.hpp>
#include <DTEngine/RenderingManager.hpp>
#include <DTEngine/PhysicsManager.hpp>
#include <DTEngine/Camera.hpp>
#include <DTEngine/ScreenManager.hpp>

#include "Player/PlayerMovement.hpp"
#include "Player/PlayerInput.hpp"
#include "SuperComponent.hpp"
#include "CameraFollow.hpp"
#include "DebugHud.hpp"
#include "UI/MainMenu.hpp"

#include <iostream>

using namespace DTEngine;

namespace {
    EntityHandle<GameObject> GenerateGroundObj()
    {
        auto obj = WorldManager::Instantiate();
        obj->SetLayer("Ground");
        auto s = obj->AddComponent<SpriteRenderer>();
        auto r = obj->AddComponent<Rigidbody>();
        auto b = obj->AddComponent<BoxCollider>();
        s->color = Vector4(0.6f, 1.0f, 0.6f, 1.0f);
        r->isKinematic = true;
        r->gravityScale = 0.0f;

        return obj;
    }

    // Example World
    void BuildEWTerrain(Vector2 playerPos)
    {
        auto g1 = GenerateGroundObj();
        Vector2 g1Pos = Vector2();
        Vector2 screenBounds = Camera::main->ScreenToWorldPoint(ScreenManager::GetScreenSize());
        g1Pos.y = screenBounds.y + 0.41f;
        g1->transform->SetPosition(g1Pos);
        g1->transform->SetScale(Vector2(screenBounds.x * 2, 1.0f));
        g1->GetComponent<SpriteRenderer>()->enabled = false;
    }
}

Game::Game()
{
    RenderingManager::LoadSprite("pose.png", 1920.0f);
    PhysicsManager::SetGravity(Vector2(0.0f, -9.8f * 2));
    PhysicsManager::CreateLayer("Player");
    PhysicsManager::CreateLayer("Enemy");
    PhysicsManager::CreateLayer("Ground");

    int exampleScene = WorldManager::RegisterWorld("Example scene", []() {
        // Player
        auto player = WorldManager::Instantiate("Player");
        player->AddComponent<PlayerMovement>();
        auto p_input = player->AddComponent<PlayerInput>();
        player->transform->SetPosition(Vector2(0.0f, 0.0f));
        player->SetLayer("Player");
        player->AddComponent<Rigidbody>();
        player->AddComponent<BoxCollider>();
        auto spr = player->AddComponent<SpriteRenderer>();
        spr->color = Vector4(1.0f, 0.6f, 1.0f, 1.0f);
        spr->renderOrder = 1;

        // Managers
        auto managers = WorldManager::Instantiate("Managers");
        auto mainMenu = managers->AddComponent<MainMenu>();
        mainMenu->SetPlayerInput(p_input);

        // Camera
        /*
        auto cam = Camera::main->gameObject.AddComponent<CameraFollow>();
        //cam->SetTarget(player->transform);
        Vector2 camOffset = Vector2(0.0f, 7.5f);
        cam->SetOffset(camOffset);
        cam->gameObject.transform->SetPosition(player->transform->GetPosition() + camOffset);
        */
        Camera::main->fov *= 2;

        // Terrain
        BuildEWTerrain(player->transform->GetPosition());
    });

    int debughudIndex = WorldManager::RegisterWorld("Debug HUD", []() {
        auto obj = WorldManager::Instantiate();
        obj->AddComponent<DebugHud>();
    });

    WorldManager::LoadWorld(exampleScene);
}