#ifndef INCLUDED_DEBUGHUD_H
#define INCLUDED_DEBUGHUD_H
#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GUI.hpp>

class DebugHud : public Component {
public:
    DebugHud(GameObject& go) : Component(go) {}

    void OnGUI() {
        GUI::Box({ 20, 20, 300, 120 });                                          // canto superior esquerdo
        GUI::Box({ 40, 40, 100, 100 });                                          // sobreposto: mais escuro onde cruza
        GUI::DrawSprite({ 360, 20, 128, 128 }, 1);                               // grid.png (sprite interno 1)
        GUI::DrawSprite({ 500, 20, 128, 128 }, 1, Vector4(1, 0.5f, 0.5f, 0.6f)); // tingido e translúcido
        GUI::DrawSprite({ 640, 20, 64, 64 }, 999);                               // inválido: um aviso só
    }
};

#endif