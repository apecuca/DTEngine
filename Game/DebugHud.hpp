#ifndef INCLUDED_DEBUGHUD_H
#define INCLUDED_DEBUGHUD_H
#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GUI.hpp>
#include <DTEngine/InputManager.hpp>
#include <DTEngine/WorldManager.hpp>

#include <iostream>
#include <string>

class DebugHud : public Component {
public:
    DebugHud(GameObject& go) : Component(go) {}

    void OnGUI() override {
        // ---- Phase 1 ----
        GUI::Box({ 20, 20, 300, 120 });                                          // top-left corner
        GUI::Box({ 40, 40, 100, 100 });                                          // overlapping: darker where they cross
        GUI::DrawSprite({ 360, 20, 128, 128 }, 1);                               // grid.png (internal sprite 1)
        GUI::DrawSprite({ 500, 20, 128, 128 }, 1, Vector4(1, 0.5f, 0.5f, 0.2f)); // tinted and translucent
        GUI::DrawSprite({ 640, 20, 64, 64 }, 999);                               // invalid: warns only once

        // ---- Phase 2 ----
        // Order: the lambda runs inside the call, so a click prints "[DebugHud] 12"
        bool clicked = false;
        GUI::Button({ 20, 180, 140, 40 }, "A", [&] { std::cout << "[DebugHud] 1"; clicked = true; });
        if (clicked) std::cout << "2\n";

        // Overlap: in the shared area only C (drawn later) reacts
        GUI::Button({ 200, 180, 140, 40 }, "B", [] { std::cout << "[DebugHud] B\n"; });
        GUI::Button({ 260, 200, 140, 40 }, "C", [] { std::cout << "[DebugHud] C\n"; });

        // Box on top blocks: the left half of D clicks, the right half doesn't
        GUI::Button({ 20, 260, 140, 40 }, "D", [] { std::cout << "[DebugHud] D\n"; });
        GUI::Box({ 90, 260, 140, 40 });

        // Duplicate ID: "E" twice warns only once; the two "F" don't warn
        // because the second one has the explicit id "F2"
        GUI::Button({ 20, 320, 60, 30 }, "E", [] { std::cout << "[DebugHud] E1\n"; });
        GUI::Button({ 90, 320, 60, 30 }, "E", [] { std::cout << "[DebugHud] E2\n"; });
        GUI::Button({ 170, 320, 60, 30 }, "F", [] { std::cout << "[DebugHud] F1\n"; });
        GUI::Button({ 240, 320, 60, 30 }, "F", "F2", [] { std::cout << "[DebugHud] F2\n"; });

        // Text that changes every frame with a fixed id: the button works normally.
        // Without the id, the ID would change every frame and the button would never react
        frame++;
        GUI::Button({ 320, 320, 100, 30 }, "G" + std::to_string(frame), "G",
                    [] { std::cout << "[DebugHud] G\n"; });

        // The sprite blocks only on its opaque pixels: H reacts outside the figure and
        // not over it; the sprite's transparent part lets the click through to the desktop
        GUI::Button({ 560, 230, 160, 60 }, "H", [] { std::cout << "[DebugHud] H\n"; });
        GUI::DrawSprite({ 440, 180, 384, 216 }, 2);                              // pose.png

        // An invisible sprite (tint alpha 0) still blocks: the left half of I
        // clicks, the right half (under the invisible grid) doesn't
        GUI::Button({ 20, 420, 140, 40 }, "I", [] { std::cout << "[DebugHud] I\n"; });
        GUI::DrawSprite({ 90, 420, 140, 40 }, 1, Vector4(1, 1, 1, 0));

        // ---- Phase 3 ----
        // Accents and a line break, in the default font (label: upper left, not solid)
        GUI::Label({ 20, 480, 400, 60 }, "Ação: ãçé ÁÉ\nSegunda linha");

        // Box text sits at the top center (box style)
        GUI::Box({ 440, 420, 200, 80 }, "Painel");

        // CalcSize: a box exactly fitting its text plus the 6 px padding
        Vector2 size = GUI::CalcSize("Tamanho exato", GUI::GetSkin().box);
        GUI::Box({ 660, 420, size.x, size.y }, "Tamanho exato");

        // Alignment: the skin is read at call time, so changing it between
        // calls styles just the next element (restored afterwards)
        GUIStyle& label = GUI::GetSkin().label;
        const GUIStyle savedLabel = label;
        const TextAnchor anchors[] = { TextAnchor::UpperLeft, TextAnchor::MiddleCenter, TextAnchor::LowerRight };
        const char* names[] = { "UpperLeft", "MiddleCenter", "LowerRight" };
        for (int i = 0; i < 3; i++) {
            Rect cell { 20.0f + i * 200.0f, 560, 180, 80 };
            GUI::Box(cell);
            label.alignment = anchors[i];
            GUI::Label(cell, names[i]);
        }

        // Invalid font: warns once and falls back to the default font
        label.font = 99;
        GUI::Label({ 20, 660, 400, 30 }, "Fonte 99 (aviso único)");
        label = savedLabel;
    }

    // IsPointerOverUI in Update (before OnGUI), logging only when it changes
    void Update() override {
        const bool over = GUI::IsPointerOverUI();
        if (over != wasOverUI) {
            //std::cout << "[DebugHud] IsPointerOverUI: " << (over ? "true" : "false") << "\n";
            wasOverUI = over;
        }


        if (InputManager::GetKeyDown(DTK_ALPHA1))
            WorldManager::LoadWorld("First");

        if (InputManager::GetKeyDown(DTK_ALPHA2))
            WorldManager::LoadWorld(1);
    }

private:
    bool wasOverUI = false;
    int frame = 0;
};

#endif
