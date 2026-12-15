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

    // Background colors: the check box. textColor: the label and the check
    // mark. The padding separates the box from the rect's left edge and
    // sizes it (box side = rect height - 2 x padding)
    GUIStyle toggle {
        .normal = { 0.22f, 0.22f, 0.26f, 0.95f },
        .hover  = { 0.30f, 0.30f, 0.36f, 0.95f },
        .active = { 0.14f, 0.14f, 0.17f, 1.00f },
        .alignment = TextAnchor::MiddleLeft
    };

    // The track, over the whole rect (normal and hover; no text)
    GUIStyle slider {
        .normal = { 0.08f, 0.08f, 0.10f, 0.90f },
        .hover  = { 0.11f, 0.11f, 0.13f, 0.90f }
    };

    // The square handle; active while it's being dragged
    GUIStyle sliderThumb {
        .normal = { 0.36f, 0.36f, 0.42f, 1.00f },
        .hover  = { 0.46f, 0.46f, 0.54f, 1.00f },
        .active = { 0.56f, 0.56f, 0.66f, 1.00f }
    };
};

}

#endif
