#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

class PlayerInput;
class PlayerBrain;
class GameManager;

using namespace DTEngine;

class MainMenu : public Component
{
public:
	virtual ~MainMenu();
	MainMenu(GameObject& _gameObject);

	void Awake() override;
	void LateUpdate() override;
	void OnGUI() override;
	void OnApplicationQuit() override;

	void SetPlayerHandles(EntityHandle<PlayerInput>& input, EntityHandle<PlayerBrain>& brain) {
		p_input = input;
		p_brain = brain;
	}

private:
	void ToggleMenu(bool value);
	void DrawMainMenu();
	void DrawDebugHud();

private:
	EntityHandle<PlayerInput> p_input;
	EntityHandle<PlayerBrain> p_brain;
	EntityHandle<GameManager> mng_game;

	bool menuOpen = false;
	bool debugging = true;
	Vector2 menuPos;
	Vector2 menuOffset;
};