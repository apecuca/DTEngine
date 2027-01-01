#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>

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

	void SetPlayerHandles(EHandle<PlayerInput>& input, EHandle<PlayerBrain>& brain) {
		p_input = input;
		p_brain = brain;
	}

private:
	void ToggleMenu(bool value);
	void DrawMainMenu();
	void DrawDebugHud();

private:
	EHandle<PlayerInput> p_input;
	EHandle<PlayerBrain> p_brain;
	EHandle<GameManager> mng_game;

	bool menuOpen = false;
	bool debugging = true;
	Vector2 menuPos;
	Vector2 menuOffset;
};