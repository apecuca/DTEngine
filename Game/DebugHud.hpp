#pragma once

#include <DTEngine/Component.hpp>
#include <DTEngine/GUI.hpp>
#include <DTEngine/GUILayout.hpp>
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

        // ---- ProgressBar ----
        // Skin's look, animated (no text of its own: a Label beside it)
        const float anim = 0.5f + 0.5f * std::sin(frame * 0.03f);
        GUI::ProgressBar({ 880, 610, 220, 20 }, anim, 0.0f, 1.0f);
        GUI::Label({ 1110, 605, 200, 30 }, std::to_string((int)std::lround(anim * 100)) + "%");

        // Follows the Phase 4 volume slider
        GUI::ProgressBar({ 880, 640, 220, 20 }, volume, 0.0f, 1.0f);
        GUI::Label({ 1110, 635, 200, 30 }, "= Volume");

        // The track's padding insets the fill: 6 px (green track) vs 0
        GUI::ProgressBar({ 880, 670, 105, 20 }, anim, 0.0f, 1.0f, greenTrack, orangeFill);
        GUI::ProgressBar({ 995, 670, 105, 20 }, anim, 0.0f, 1.0f, noPaddingTrack, orangeFill);

        // Sprites: pill track and a 9-sliced fill that keeps its corners even almost empty
        GUI::ProgressBar({ 880, 700, 220, 24 }, anim, 0.0f, 1.0f, spriteTrack, spriteFill);

        // Inverted (min > max): full when the animated value is at 0
        GUI::ProgressBar({ 880, 734, 220, 20 }, anim, 1.0f, 0.0f);

        // Blocks like a widget: the right half of the button, under the bar, doesn't react
        GUI::Button({ 1120, 730, 140, 36 }, "Sob a barra", [] { std::cout << "[DebugHud] Sob a barra\n"; });
        GUI::ProgressBar({ 1190, 738, 140, 20 }, anim, 0.0f, 1.0f);

        // ---- Phase 5 ----
        // Button with a sprite per state, 9-sliced: the wide, the short and the
        // tiny one (smaller than its borders) keep their rounded corners. Widgets
        // with sprites catch the mouse only on opaque pixels: the transparent
        // corners let clicks through to the desktop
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

        // ---- Phase 6 ----
        // Area: a vertical layout from its corner, clipped to it. Items 4 px apart
        GUI::Image({ 1420, 320, 300, 460 }, panel);
        GUILayout::BeginArea({ 1420, 320, 300, 460 });
        GUILayout::Label("GUILayout", titleStyle);                               // full width: centered title
        GUILayout::Button("Largura cheia", [] { std::cout << "[DebugHud] Largura cheia\n"; });
        GUILayout::Button("120 px", [] { std::cout << "[DebugHud] 120 px\n"; }, { .width = 120 });

        // Row: a nested vertical (as wide as its widest button), a button and a
        // toggle, each as wide as its text. The next row starts below the tallest
        GUILayout::BeginHorizontal();
        GUILayout::BeginVertical();
        GUILayout::Button("Cima", [] { std::cout << "[DebugHud] Cima\n"; });
        GUILayout::Button("Baixo longo", [] { std::cout << "[DebugHud] Baixo longo\n"; });
        GUILayout::EndVertical();
        GUILayout::Button("Lado", [] { std::cout << "[DebugHud] Lado\n"; });
        layoutToggle = GUILayout::Toggle(layoutToggle, "Ligado");
        GUILayout::EndHorizontal();

        // Space, then a slider at its automatic size (120 px in a row) and its value
        GUILayout::Space(10);
        GUILayout::BeginHorizontal();
        layoutSlider = GUILayout::HorizontalSlider(layoutSlider, 0.0f, 1.0f, { .id = "layoutSlider" });
        GUILayout::Label(std::to_string((int)std::lround(layoutSlider * 100)) + "%");
        GUILayout::EndHorizontal();
        GUILayout::ProgressBar(layoutSlider, 0.0f, 1.0f);                       // full width, follows the slider

        // Text that changes with a fixed id: keeps its click and hover
        GUILayout::BeginHorizontal();
        GUILayout::Button("Vida: " + std::to_string(layoutHp), [&] { layoutHp += 5; }, { .id = "vidaLayout" });
        if (GUI::IsItemHovered("vidaLayout"))
            GUILayout::Label("(mouse em cima)");
        GUILayout::EndHorizontal();

        // Phase 5 styles through the style overloads
        GUILayout::Button("Sprite no layout", spriteButton, [] { std::cout << "[DebugHud] Sprite no layout\n"; });
        layoutSpriteToggle = GUILayout::Toggle(layoutSpriteToggle, "Toggle sprite (layout)", spriteToggleBox, spriteCheck);
        layoutSpriteSlider = GUILayout::HorizontalSlider(layoutSpriteSlider, 0.0f, 1.0f, spriteTrack, spriteThumb,
                                                         { .id = "layoutSpriteSlider" });

        // Taller than the room left: cut at the area's bottom edge (not drawn nor clickable below it)
        GUILayout::Button("Cortado pela área", [] { std::cout << "[DebugHud] Cortado pela área\n"; }, { .height = 200 });
        GUILayout::EndArea();

        // No area: the layout starts at the corner of the current group
        GUI::BeginGroup({ 1420, 790, 300, 40 });
        GUILayout::BeginHorizontal();
        GUILayout::Label("Sem área:");
        GUILayout::Button("No canto do grupo", [] { std::cout << "[DebugHud] No canto do grupo\n"; });
        GUILayout::EndHorizontal();
        GUI::EndGroup();

        // ---- Phase 7 ----
        using namespace DTEngine::GUILiterals;

        // Lower-right corner, 20 px in from both edges, with the panel behind it
        const Rect score = GUI::Anchored(Anchor::LowerRight, 200, 40, { -20, -20 });
        GUI::Image(score, panel);
        GUI::Label(score, "Pontos: 10", titleStyle);

        // 30% wide, full-height sidebar, toggled from above the score (it blocks the mouse while shown)
        showSidebar = GUI::Toggle(GUI::Anchored(Anchor::LowerRight, 200, 30, { -20, -70 }), showSidebar,
                                  "Barra lateral 30%");
        if (showSidebar)
            GUI::Image(GUI::Anchored(Anchor::MiddleLeft, 30_pct, 100_pct), Vector4(0.2f, 0.4f, 0.8f, 0.35f));

        // Screen size, in the right margin
        Vector2 screen = GUI::GetScreenSize();
        GUI::Label(GUI::Anchored(Anchor::UpperRight, 170, 30, { -10, 320 }),
                   "Tela: " + std::to_string((int)screen.x) + " x " + std::to_string((int)screen.y));

        // Inside a group the container is the group: corners, a half-size
        // centered panel and a button at half its width, 8 px above its bottom
        GUI::BeginGroup(GUI::Anchored(Anchor::LowerCenter, 400, 160, { 0, -20 }));
        GUI::Image(GUI::Anchored(Anchor::UpperLeft, 100_pct, 100_pct), panel);
        GUI::Label(GUI::Anchored(Anchor::UpperLeft, 60, 24, { 4, 4 }), "UL");
        GUI::Label(GUI::Anchored(Anchor::UpperRight, 30, 24, { -4, 4 }), "UR");
        const Rect half = GUI::Anchored(Anchor::MiddleCenter, 50_pct, 50_pct);
        GUI::Image(half, Vector4(0.25f, 0.25f, 0.30f, 0.95f));
        GUI::Label(half, "50% x 50%", titleStyle);
        GUI::Button(GUI::Anchored(Anchor::LowerCenter, 50_pct, 30, { 0, -8 }), "Metade da largura",
                    [] { std::cout << "[DebugHud] Metade da largura\n"; });
        GUI::EndGroup();

        // Percentages in GUILayout: of the area's width, also inside a row.
        // The area itself is anchored to the lower-left corner
        const Rect percentArea = GUI::Anchored(Anchor::LowerLeft, 300, 210, { 20, -20 });
        GUI::Image(percentArea, panel);
        GUILayout::BeginArea(percentArea);
        GUILayout::Label("GUILayout em %", titleStyle);
        GUILayout::Button("50% da área", [] { std::cout << "[DebugHud] 50%\n"; }, { .width = 50_pct });
        GUILayout::Button("Fixo 120 px", [] { std::cout << "[DebugHud] Fixo 120 px\n"; }, { .width = 120 });
        GUILayout::BeginHorizontal();
        GUILayout::Button("25%", [] { std::cout << "[DebugHud] 25%\n"; }, { .width = 25_pct });
        GUILayout::Button("70%", [] { std::cout << "[DebugHud] 70%\n"; }, { .width = 70_pct });
        GUILayout::EndHorizontal();

        // A percentage where the group has no width: automatic, warned once
        GUILayout::BeginHorizontal();
        GUILayout::BeginVertical();
        GUILayout::Button("Sem largura", [] { std::cout << "[DebugHud] Sem largura\n"; }, { .width = 50_pct });
        GUILayout::EndVertical();
        GUILayout::EndHorizontal();
        GUILayout::EndArea();

        // ---- Font size (SDF) ----
        // One font (0) at six sizes, side by side, bottoms aligned. Each rect
        // comes from CalcSize at its own size, so the panel fits them all
        GUI::Image({ 20, 700, 720, 70 }, panel);
        GUIStyle sized = GUI::GetSkin().label;
        sized.alignment = TextAnchor::LowerLeft;
        float sizedX = 20.0f;
        for (float fontSize : { 10.0f, 14.0f, 18.0f, 24.0f, 36.0f, 56.0f }) {
            sized.fontSize = fontSize;
            const std::string text = "Ação " + std::to_string((int)fontSize);
            const Vector2 textSize = GUI::CalcSize(text, sized);
            GUI::Label({ sizedX, 700, textSize.x, 70 }, text, sized);
            sizedX += textSize.x;
        }

        // Button with bigger text: same skin look, only fontSize changes
        GUIStyle bigButton = GUI::GetSkin().button;
        bigButton.fontSize = 28.0f;
        GUI::Button({ 20, 778, 200, 52 }, "Grande", bigButton, [] { std::cout << "[DebugHud] Grande\n"; });

        // CalcSize at 40 px: the panel fits the text exactly (plus the 6 px padding)
        GUIStyle bigTitle = titleStyle;
        bigTitle.fontSize = 40.0f;
        const Vector2 bigSize = GUI::CalcSize("CalcSize 40", bigTitle);
        GUI::Image({ 230, 778, bigSize.x, bigSize.y }, panel);
        GUI::Label({ 230, 778, bigSize.x, bigSize.y }, "CalcSize 40", bigTitle);

        // Size animated every frame between 16 and 64 px: scales smoothly, no new atlas
        GUIStyle pulse = titleStyle;
        pulse.alignment = TextAnchor::MiddleCenter;
        pulse.fontSize = 40.0f + 24.0f * std::sin(frame * 0.05f);
        GUI::Label({ 520, 778, 220, 60 }, "Pulso", pulse);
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
        spriteFill = GUIStyle { .normalSprite = sprites.button, .border = { 12, 12, 12, 12 } };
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

        // GetScreenSize works in Update too: logs at start and after every resize
        const Vector2 screen = GUI::GetScreenSize();
        if (screen.x != lastScreenSize.x || screen.y != lastScreenSize.y) {
            std::cout << "[DebugHud] GetScreenSize (Update): " << screen.x << " x " << screen.y << "\n";
            lastScreenSize = screen;
        }

        if (InputManager::GetKeyDown(DTK_ALPHA1))
            WorldManager::LoadWorld(0);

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

    // Phase 6: values of the GUILayout widgets
    bool layoutToggle = false;
    float layoutSlider = 0.25f;
    int layoutHp = 100;
    bool layoutSpriteToggle = false;
    float layoutSpriteSlider = 0.75f;

    // Phase 7
    bool showSidebar = false;
    Vector2 lastScreenSize;

    // ProgressBar: an orange fill, a track without padding (the fill touches
    // its edges) and a sprite fill (built in Start)
    GUIStyle orangeFill { .normal = { 0.95f, 0.55f, 0.10f, 1.00f } };
    GUIStyle noPaddingTrack {
        .normal = { 0.08f, 0.08f, 0.10f, 0.90f },
        .padding = 0.0f
    };
    GUIStyle spriteFill;
};