#ifndef INCLUDED_DEBUGHUD_H
#define INCLUDED_DEBUGHUD_H
#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GUI.hpp>
#include <DTEngine/InputManager.hpp>

class DebugHud : public Component {
public:
    DebugHud(GameObject& go) : Component(go) {}
    int frames = 0;
    bool unbalanced = false;
    void OnGUI() override {
        if (++frames % 60 == 0) std::cout << "[DebugHud] OnGUI " << frames << "\n";
        if (unbalanced) { GUI::PushID("leak"); unbalanced = false; }
    }
    void Update() override {
        GUI::PushID(1);                              // deve avisar 1x e ser ignorado
        if (InputManager::GetKeyDown(DTK_U)) unbalanced = true;
        if (InputManager::GetKeyDown(DTK_E)) enabled = false;
    }
};

#endif