#ifndef INCLUDED_DEBUGHUD_H
#define INCLUDED_DEBUGHUD_H
#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GUI.hpp>
#include <DTEngine/InputManager.hpp>
#include <DTEngine/RenderingManager.hpp>
#include <DTEngine/WorldManager.hpp>

#include <cmath>
#include <iostream>
#include <string>

class DebugHud : public Component {
public:
    DebugHud(GameObject& go) : Component(go) {}

    void OnGUI() override {
        // Before any widget of this OnGUI: always false
        const bool hoverAtStart = GUI::IsItemHovered();

        // ---- Phase 1 ----
        GUI::Image({ 20, 20, 300, 120 }, panel);                                 // top-left corner
        GUI::Image({ 40, 40, 100, 100 }, panel);                                 // overlapping: darker where they cross
        GUI::Image({ 360, 20, 128, 128 }, 1);                                    // grid.png (internal sprite 1)
        GUI::Image({ 500, 20, 128, 128 }, 1, Vector4(1, 0.5f, 0.5f, 0.2f));      // tinted and translucent
        GUI::Image({ 640, 20, 64, 64 }, 999);                                    // invalid: warns only once
        GUI::Image({ 720, 20, 40, 40 });                                         // no sprite, no tint: white square (sprite 0)

        // ---- Phase 2 ----
        // Order: the lambda runs inside the call, so a click prints "[DebugHud] 12"
        bool clicked = false;
        GUI::Button({ 20, 180, 140, 40 }, "A", [&] { std::cout << "[DebugHud] 1"; clicked = true; });
        if (clicked) std::cout << "2\n";

        // Overlap: in the shared area only C (drawn later) reacts
        GUI::Button({ 200, 180, 140, 40 }, "B", [] { std::cout << "[DebugHud] B\n"; });
        GUI::Button({ 260, 200, 140, 40 }, "C", [] { std::cout << "[DebugHud] C\n"; });

        // An image on top blocks: the left half of D clicks, the right half doesn't
        GUI::Button({ 20, 260, 140, 40 }, "D", [] { std::cout << "[DebugHud] D\n"; });
        GUI::Image({ 90, 260, 140, 40 }, panel);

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
        GUI::Image({ 440, 180, 384, 216 }, 2);                                   // pose.png

        // An invisible sprite (tint alpha 0) still blocks: the left half of I
        // clicks, the right half (under the invisible grid) doesn't
        GUI::Button({ 20, 420, 140, 40 }, "I", [] { std::cout << "[DebugHud] I\n"; });
        GUI::Image({ 90, 420, 140, 40 }, 1, Vector4(1, 1, 1, 0));

        // ---- Phase 3 ----
        // Accents and a line break, in the default font (label: upper left, not solid)
        GUI::Label({ 20, 480, 400, 60 }, "Ação: ãçé ÁÉ\nSegunda linha");

        // Panel with a title: an Image with a Label over it (title style: top center)
        GUI::Image({ 440, 420, 200, 80 }, panel);
        GUI::Label({ 440, 420, 200, 80 }, "Painel", titleStyle);

        // CalcSize: a panel exactly fitting its text plus the style's 6 px padding
        Vector2 size = GUI::CalcSize("Tamanho exato", titleStyle);
        GUI::Image({ 660, 420, size.x, size.y }, panel);
        GUI::Label({ 660, 420, size.x, size.y }, "Tamanho exato", titleStyle);

        // Alignment: the skin is read at call time, so changing it between
        // calls styles just the next element (restored afterwards)
        GUIStyle& label = GUI::GetSkin().label;
        const GUIStyle savedLabel = label;
        const TextAnchor anchors[] = { TextAnchor::UpperLeft, TextAnchor::MiddleCenter, TextAnchor::LowerRight };
        const char* names[] = { "UpperLeft", "MiddleCenter", "LowerRight" };
        for (int i = 0; i < 3; i++) {
            Rect cell { 20.0f + i * 200.0f, 560, 180, 80 };
            GUI::Image(cell, panel);
            label.alignment = anchors[i];
            GUI::Label(cell, names[i]);
        }

        // Invalid font: warns once and falls back to the default font
        label.font = 99;
        GUI::Label({ 20, 660, 400, 30 }, "Fonte 99 (aviso único)");
        label = savedLabel;

        // ---- Phase 4 ----
        // Toggle: returns the new value; logs when it changes
        const bool newShowTips = GUI::Toggle({ 880, 20, 220, 30 }, showTips, "Mostrar dicas");
        if (newShowTips != showTips)
            std::cout << "[DebugHud] Mostrar dicas: " << (newShowTips ? "on" : "off") << "\n";
        showTips = newShowTips;

        // Slider with an automatic ID; keeps dragging with the mouse outside the track
        volume = GUI::HorizontalSlider({ 880, 60, 220, 24 }, volume, 0.0f, 1.0f);
        GUI::Label({ 1110, 57, 200, 30 }, "Volume: " + std::to_string((int)std::lround(volume * 100)) + "%");

        // Slider with an explicit id, queried by it before being drawn
        const bool brightnessHovered = GUI::IsItemHovered("brilho");
        brightness = GUI::HorizontalSlider({ 880, 95, 220, 24 }, brightness, 0.0f, 2.0f, "brilho");
        GUI::Label({ 1110, 92, 300, 30 }, std::string("Brilho") + (brightnessHovered ? " (mouse em cima)" : ""));

        // SetEnabled: the toggle turns the button and slider below into faded, inert widgets
        controlsEnabled = GUI::Toggle({ 880, 135, 220, 30 }, controlsEnabled, "Controles ativos");
        GUI::SetEnabled(controlsEnabled);
        GUI::Button({ 880, 170, 140, 30 }, "Inerte?", [] { std::cout << "[DebugHud] Inerte? clicado\n"; });
        inertValue = GUI::HorizontalSlider({ 1030, 173, 150, 24 }, inertValue, 0.0f, 1.0f, "inerte");
        GUI::SetEnabled(true);

        // SetColor: only the panel, its text and the button between the two calls turn reddish
        GUI::SetColor(Vector4(1.0f, 0.55f, 0.55f, 1.0f));
        GUI::Image({ 880, 215, 140, 40 }, panel);
        GUI::Label({ 880, 215, 140, 40 }, "Tint", titleStyle);
        GUI::Button({ 1030, 220, 140, 30 }, "Vermelho", [] { std::cout << "[DebugHud] Vermelho\n"; });
        GUI::SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

        // Group: local coordinates and clip. "Cortado" sticks out of the group:
        // the part outside is neither drawn nor clickable (the click goes to the desktop)
        GUI::BeginGroup({ 880, 270, 200, 100 });
        GUI::Image({ 0, 0, 200, 100 }, panel);
        GUI::Label({ 0, 0, 200, 100 }, "Grupo", titleStyle);
        GUI::Button({ 120, 60, 140, 30 }, "Cortado", [] { std::cout << "[DebugHud] Cortado\n"; });
        GUI::BeginGroup({ 10, 40, 100, 50 });                                    // nested: at (890, 310)
        GUI::Button({ 0, 10, 90, 30 }, "Interno", [] { std::cout << "[DebugHud] Interno\n"; });
        GUI::EndGroup();
        GUI::EndGroup();

        // IsItemHovered: by id before the button, and without id after it. The
        // Label in between isn't an item, so the second query still means Heal
        const bool healById = GUI::IsItemHovered("Heal");
        GUI::Button({ 880, 390, 140, 30 }, "Heal", [&] { hp += 10; std::cout << "[DebugHud] HP " << hp << "\n"; });
        GUI::Label({ 1030, 393, 200, 30 }, "HP: " + std::to_string(hp));
        const bool healLastItem = GUI::IsItemHovered();
        if (healById)
            GUI::Label({ 880, 425, 400, 30 }, "Dica (por id): restaura 10 de vida");
        if (healLastItem)
            GUI::Label({ 880, 450, 400, 30 }, "Dica (último item): restaura 10 de vida");

        // While disabled both overloads say false, even with the mouse on Heal
        GUI::SetEnabled(false);
        const bool hoverWhileDisabled = GUI::IsItemHovered("Heal") || GUI::IsItemHovered();
        GUI::SetEnabled(true);

        // Hover of the Phase 2 buttons, by key: in the B/C overlap only C; on
        // the second F only F2 (its key is the id, not the text "F"); G by its id
        auto yn = [](bool b) { return b ? "sim" : "não"; };
        std::string status = std::string("Hover  B: ") + yn(GUI::IsItemHovered("B"))
            + "  C: " + yn(GUI::IsItemHovered("C"))
            + "  F: " + yn(GUI::IsItemHovered("F"))
            + "  F2: " + yn(GUI::IsItemHovered("F2"))
            + "  G: " + yn(GUI::IsItemHovered("G"))
            + "\nInício: " + yn(hoverAtStart)
            + "  Desabilitado: " + yn(hoverWhileDisabled);
        GUI::Label({ 880, 490, 520, 60 }, status);

        // Slider with its own styles instead of the skin's: green track, orange thumb
        customValue = GUI::HorizontalSlider({ 880, 565, 220, 18 }, customValue, 0.0f, 100.0f, "custom",
                                            greenTrack, orangeThumb);
        GUI::Label({ 1110, 559, 200, 30 }, "Estilo próprio: " + std::to_string((int)std::lround(customValue)));

        // ---- Phase 5 ----
        // Button with a sprite per state, 9-sliced: the wide, the short and the
        // tiny one (smaller than its borders) keep their rounded corners
        GUI::Button({ 1420, 20, 200, 48 }, "Sprite", spriteButton, [] { std::cout << "[DebugHud] Sprite\n"; });
        GUI::Button({ 1630, 20, 80, 28 }, "Mini", spriteButton, [] { std::cout << "[DebugHud] Mini\n"; });
        GUI::Button({ 1720, 20, 16, 16 }, "", spriteButton, [] { std::cout << "[DebugHud] Tiny\n"; });

        // Only normalSprite: the same image in every state
        GUI::Button({ 1420, 78, 200, 40 }, "Só normal", normalOnlyButton, [] { std::cout << "[DebugHud] Só normal\n"; });

        // Toggle with a framed box and a green tick (no hover sprite: falls back to normal)
        spriteToggle = GUI::Toggle({ 1420, 128, 220, 34 }, spriteToggle, "Toggle com sprite",
                                   spriteToggleBox, spriteCheck);

        // Pill track (horizontal 9-slice) and a tall, narrow thumb that keeps its aspect
        spriteSlider = GUI::HorizontalSlider({ 1420, 174, 220, 24 }, spriteSlider, 0.0f, 1.0f, "spriteSlider",
                                             spriteTrack, spriteThumb);
        GUI::Label({ 1650, 171, 120, 30 }, std::to_string((int)std::lround(spriteSlider * 100)) + "%");

        // SetEnabled and SetColor apply to sprites too
        GUI::SetEnabled(false);
        GUI::Button({ 1420, 210, 140, 40 }, "Desabilitado", spriteButton, [] { std::cout << "[DebugHud] (nunca)\n"; });
        GUI::SetEnabled(true);
        GUI::SetColor(Vector4(1.0f, 0.55f, 0.55f, 1.0f));
        GUI::Button({ 1570, 210, 140, 40 }, "Tingido", spriteButton, [] { std::cout << "[DebugHud] Tingido\n"; });
        GUI::SetColor(Vector4(1.0f, 1.0f, 1.0f, 1.0f));

        // Invalid sprite in a style: warns once and draws the style's colors
        GUI::Button({ 1420, 260, 200, 40 }, "Sprite 999", invalidSpriteButton, [] { std::cout << "[DebugHud] 999\n"; });
    }

    // Loads the Phase 5 sprites (once per run: LoadWorld recreates this
    // component, and sprites are never unloaded) and builds their styles
    void Start() override {
        struct UISprites { int button, buttonHover, buttonActive, toggleBox, check, track, thumb; };
        static const UISprites sprites {
            RenderingManager::LoadSprite("ui/button.png", 100.0f),
            RenderingManager::LoadSprite("ui/button_hover.png", 100.0f),
            RenderingManager::LoadSprite("ui/button_active.png", 100.0f),
            RenderingManager::LoadSprite("ui/toggle_box.png", 100.0f),
            RenderingManager::LoadSprite("ui/check.png", 100.0f),
            RenderingManager::LoadSprite("ui/track.png", 100.0f),
            RenderingManager::LoadSprite("ui/thumb.png", 100.0f)
        };

        spriteButton = GUIStyle {
            .normalSprite = sprites.button,
            .hoverSprite = sprites.buttonHover,
            .activeSprite = sprites.buttonActive,
            .border = { 12, 12, 12, 12 }
        };
        normalOnlyButton = GUIStyle { .normalSprite = sprites.button, .border = { 12, 12, 12, 12 } };
        spriteToggleBox = GUIStyle { .alignment = TextAnchor::MiddleLeft, .normalSprite = sprites.toggleBox };
        spriteCheck = GUIStyle { .normalSprite = sprites.check };
        spriteTrack = GUIStyle { .normalSprite = sprites.track, .border = { 8, 0, 8, 0 } };
        spriteThumb = GUIStyle { .normalSprite = sprites.thumb };
        invalidSpriteButton = GUI::GetSkin().button;
        invalidSpriteButton.normalSprite = 999;
    }

    // IsPointerOverUI in Update (before OnGUI), logging only when it changes
    void Update() override {
        const bool over = GUI::IsPointerOverUI();
        if (over != wasOverUI) {
            //std::cout << "[DebugHud] IsPointerOverUI: " << (over ? "true" : "false") << "\n";
            wasOverUI = over;
        }

        // Outside OnGUI: warns once and returns false
        GUI::IsItemHovered();


        if (InputManager::GetKeyDown(DTK_ALPHA1))
            WorldManager::LoadWorld("First");

        if (InputManager::GetKeyDown(DTK_ALPHA2))
            WorldManager::LoadWorld(1);
    }

private:
    bool wasOverUI = false;
    int frame = 0;

    bool showTips = false;
    float volume = 0.5f;
    float brightness = 1.0f;
    bool controlsEnabled = true;
    float inertValue = 0.3f;
    int hp = 100;
    float customValue = 25.0f;

    // Dark translucent panel color (what GUI::Box drew before it became GUI::Image)
    Vector4 panel { 0.10f, 0.10f, 0.12f, 0.85f };

    // Text centered at the top, with the same padding as a button
    GUIStyle titleStyle {
        .alignment = TextAnchor::UpperCenter,
        .padding = 6.0f
    };

    // Styles passed straight to the slider (the skin stays untouched)
    GUIStyle greenTrack {
        .normal = { 0.05f, 0.25f, 0.10f, 0.90f },
        .hover  = { 0.08f, 0.35f, 0.14f, 0.90f }
    };
    GUIStyle orangeThumb {
        .normal = { 0.95f, 0.55f, 0.10f, 1.00f },
        .hover  = { 1.00f, 0.65f, 0.25f, 1.00f },
        .active = { 1.00f, 0.80f, 0.45f, 1.00f }    // while dragged
    };

    // Phase 5: sprite styles, built in Start once the sprites are loaded
    bool spriteToggle = true;
    float spriteSlider = 0.5f;
    GUIStyle spriteButton, normalOnlyButton, spriteToggleBox, spriteCheck, spriteTrack, spriteThumb;
    GUIStyle invalidSpriteButton;
};

#endif
