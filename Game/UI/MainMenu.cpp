#include "MainMenu.hpp"

#include <DTEngine/InputManager.hpp>
#include <DTEngine/GUI.hpp>
#include <DTEngine/GUILayout.hpp>
#include <DTEngine/GUIStyle.hpp>
#include <DTEngine/Utils.hpp>
#include <DTEngine/RenderingManager.hpp>
#include <DTEngine/Sprite.hpp>
#include <DTEngine/TimeManager.hpp>
#include <DTEngine/Camera.hpp>
#include <DTEngine/WorldManager.hpp>
#include <DTEngine/ApplicationManager.hpp>

#include "../Player/PlayerInput.hpp"
#include "../Player/PlayerBrain.hpp"
#include "../Managers/GameManager.hpp"

#include <iostream>

MainMenu::~MainMenu()
{
    //
}

MainMenu::MainMenu(GameObject& _gameObject) :
    Component(_gameObject)
{
    //
}

void MainMenu::Awake()
{
    menuOffset = Vector2(0.9f, 0.32);

    mng_game = gameObject.GetComponent<GameManager>();
}

void MainMenu::LateUpdate()
{
    if (p_input->GetClickedPlayer()) {
        if (!menuOpen)
            ToggleMenu(true);
    }
    else if ((InputManager::GetMouseButtonDown(DTK_MOUSEL) || InputManager::GetMouseButtonDown(DTK_MOUSER))
        && menuOpen && !GUI::IsPointerOverUI())
        ToggleMenu(false);

    if (InputManager::GetKeyDown(DTK_F3))
        debugging = !debugging;

    if (InputManager::GetKeyDown(DTK_ALPHA1))
        WorldManager::LoadWorld(0);

    //if (InputManager::GetKeyDown(DTK_ALPHA2))
    //    WorldManager::LoadWorld(1);
}

void MainMenu::OnGUI()
{
    if (menuOpen)   DrawMainMenu();
    if (debugging)  DrawDebugHud();
}

void MainMenu::DrawMainMenu()
{
    // Sized by its contents, growing up and right from menuPos
    GUILayout::BeginArea(menuPos, Anchor::LowerLeft);
    GUILayout::BeginVertical(GUI::GetSkin().box, { .width = 160 });

    // The label already spans the group's width: only its text needs centering
    GUIStyle titleStyle = GUI::GetSkin().label;
    titleStyle.alignment = TextAnchor::MiddleCenter;
    GUILayout::Label("Menu", titleStyle);

    GUILayout::Button("Close game", [] { ApplicationManager::Quit(); });

    GUILayout::EndVertical();

    Vector2 size = GUI::CalcSize("X", GUI::GetSkin().button);
    size.y = size.x;
    GUI::Button(GUI::Anchored(Anchor::UpperRight, size.x, size.y, { size.x / 3, -size.y / 3 }), "X", [this] { ToggleMenu(false); });

    GUILayout::EndArea();
}

void MainMenu::DrawDebugHud()
{
    // Settings
    GUIStyle textStyle = GUI::GetSkin().label;
    textStyle.alignment = TextAnchor::MiddleLeft;

    GUIStyle titleStyle = textStyle;
    titleStyle.fontSize = 25;

    // Draw
    GUILayout::BeginArea(Vector2(50, 125), Anchor::UpperLeft);
    GUILayout::BeginVertical(GUI::GetSkin().box);

    GUILayout::Label("Debug info", titleStyle);
    // Player info
    GUILayout::Label("Player position: " + p_input->gameObject.transform->GetPosition().ToStr(), textStyle);
    GUILayout::Label(std::string("Current state: ") + StateToString(p_brain->GetCurrentState()), textStyle);
    GUILayout::Label(std::string("Next state: ") + StateToString(p_brain->GetNextState()), textStyle);
    GUILayout::Label(std::string("State timer: ") + std::to_string(p_brain->GetStateTimer()), textStyle);
    // Managers info
    GUILayout::Label(std::string("Coin timer: ") + std::to_string(mng_game->GetCoinTimer()), textStyle);
    GUILayout::Label(std::string("Coin count: ") + std::to_string(mng_game->GetLiveCoinCount()), textStyle);
    GUILayout::Space(20);
    GUILayout::Label(ApplicationManager::GetProductName() + " v" + ApplicationManager::GetVersion(), textStyle);

    GUILayout::EndVertical();
    GUILayout::EndArea();
}

void MainMenu::OnApplicationQuit()
{
    std::cout << ApplicationManager::GetProductName() << " "
              << ApplicationManager::GetVersion() << " quitting\n";
}

void MainMenu::ToggleMenu(bool value)
{
    menuOpen = value;
    menuPos = Camera::main->WorldToScreenPoint(p_input->gameObject.transform->GetPosition() + menuOffset);
}