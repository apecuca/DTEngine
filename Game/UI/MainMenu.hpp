#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GameObject.hpp>
#include <DTEngine/EntityHandle.hpp>

class PlayerInput;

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

	void SetPlayerInput(EntityHandle<PlayerInput>& component) { p_input = component; }

private:
	void ToggleMenu(bool value);

private:
	EntityHandle<PlayerInput> p_input;

	bool menuOpen = false;
	Vector2 menuPos;
	Vector2 menuOffset;
};