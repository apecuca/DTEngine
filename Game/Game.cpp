#include "Game.hpp"

#include <DTEngine/World.hpp>
#include <DTEngine/Component.hpp>
#include <DTEngine/SpriteRenderer.hpp>
#include <DTEngine/WorldManager.hpp>
#include <DTEngine/RenderingManager.hpp>
#include <DTEngine/PhysicsManager.hpp>
#include <DTEngine/Camera.hpp>
#include <DTEngine/ScreenManager.hpp>
#include <DTEngine/BoxCollider.hpp>
#include <DTEngine/Rigidbody.hpp>

#include "Player/PlayerMovement.hpp"
#include "Player/PlayerInput.hpp"
#include "Player/PlayerAnimation.hpp"
#include "Player/PlayerBrain.hpp"
#include "CameraFollow.hpp"
#include "DebugHud.hpp"
#include "UI/MainMenu.hpp"
#include "Managers/GameManager.hpp"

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
        g1Pos.y = screenBounds.y - 0.5f;
        g1->transform->SetPosition(g1Pos);
        g1->transform->SetScale(Vector2((screenBounds.x * 2) + 2.0f, 1.0f));
        g1->GetComponent<SpriteRenderer>()->enabled = false;
    }
}

Game::Game()
{
    // Sprites
    RenderingManager::LoadSprite("pose.png", 1920.0f);
    RenderingManager::LoadSprite("ui/button.png", 100.0f);
    RenderingManager::LoadSprite("ui/button_hover.png", 100.0f);
    RenderingManager::LoadSprite("ui/button_active.png", 100.0f);
    RenderingManager::LoadSprite("ui/toggle_box.png", 100.0f);
    RenderingManager::LoadSprite("ui/check.png", 100.0f);
    RenderingManager::LoadSprite("ui/track.png", 100.0f);
    RenderingManager::LoadSprite("ui/thumb.png", 100.0f);

    // Physics
    PhysicsManager::SetGravity(Vector2(0.0f, -9.8f * 2));
    PhysicsManager::CreateLayer("Player");
    PhysicsManager::CreateLayer("IgnorePlayer");
    PhysicsManager::CreateLayer("Interactable");
    PhysicsManager::CreateLayer("Ground");
    PhysicsManager::SetCollisionRule("Player", "IgnorePlayer", false);
    PhysicsManager::SetCollisionRule("IgnorePlayer", "IgnorePlayer", false);

    int exampleScene = WorldManager::RegisterWorld("Example scene", []() {
        // Some things
        Vector2 playerScale = Vector2(2.0f, 2.0f);
        
        // Player
        auto player = WorldManager::Instantiate("Player");
        player->SetLayer("Player");
        player->SetTag("Player");
        auto p_brain = player->AddComponent<PlayerBrain>();
        auto p_movement = player->AddComponent<PlayerMovement>();
        auto p_input = player->AddComponent<PlayerInput>();
        auto pRb = player->AddComponent<Rigidbody>();
        auto pBox = player->AddComponent<BoxCollider>();
        pBox->size = playerScale;

        // Player visual
        auto pVisual = WorldManager::Instantiate("Visual");
        pVisual->transform->SetScale(playerScale);
        pVisual->transform->SetParent(player->transform);
        auto p_anim = pVisual->AddComponent<PlayerAnimation>();
        auto spr = pVisual->AddComponent<SpriteRenderer>();
        spr->color = Vector4(1.0f, 0.6f, 1.0f, 1.0f);
        spr->renderOrder = 1;

        // Managers
        auto managers = WorldManager::Instantiate("Managers");
        auto mainMenu = managers->AddComponent<MainMenu>();
        auto mng_game = managers->AddComponent<GameManager>();
        mainMenu->SetPlayerHandles(p_input, p_brain);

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