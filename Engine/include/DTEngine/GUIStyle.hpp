#ifndef DTENGINE_GUISTYLE_H
#define DTENGINE_GUISTYLE_H

#include <DTEngine/Utils.hpp>

namespace DTEngine
{

// Where text sits inside its rect (after the style's padding)
enum class TextAnchor
{
    UpperLeft,  UpperCenter,  UpperRight,
    MiddleLeft, MiddleCenter, MiddleRight,
    LowerLeft,  LowerCenter,  LowerRight
};

// Look of one kind of GUI element. Colors are RGBA in [0, 1]
struct GUIStyle
{
    // Background color per interaction state
    Vector4 normal { 0.10f, 0.10f, 0.12f, 0.85f };
    Vector4 hover  { 0.16f, 0.16f, 0.19f, 0.90f };
    Vector4 active { 0.06f, 0.06f, 0.07f, 0.95f };

    // Font index from RenderingManager::LoadFont (0 = the engine's default font)
    int font = 0;
    Vector4 textColor { 1.0f, 1.0f, 1.0f, 1.0f };
    TextAnchor alignment = TextAnchor::MiddleCenter;

    // Space in pixels kept between the rect's edges and its text
    float padding = 6.0f;
};

// The styles used by every GUI element. Edit it through GUI::GetSkin()
struct GUISkin
{
    GUIStyle box {
        .alignment = TextAnchor::UpperCenter
    };

    // Only text is drawn: the background colors are unused
    GUIStyle label {
        .alignment = TextAnchor::UpperLeft,
        .padding = 2.0f
    };

    GUIStyle button {
        .normal = { 0.22f, 0.22f, 0.26f, 0.95f },
        .hover  = { 0.30f, 0.30f, 0.36f, 0.95f },
        .active = { 0.14f, 0.14f, 0.17f, 1.00f }    // pressed
    };
};

}

#endif
