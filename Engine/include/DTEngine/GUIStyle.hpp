#ifndef DTENGINE_GUISTYLE_H
#define DTENGINE_GUISTYLE_H

#include <DTEngine/Utils.hpp>

namespace DTEngine
{

// Look of one kind of GUI element. Colors are RGBA in [0, 1]
struct GUIStyle
{
    // Background color per interaction state
    Vector4 normal { 0.10f, 0.10f, 0.12f, 0.85f };
    Vector4 hover  { 0.16f, 0.16f, 0.19f, 0.90f };
    Vector4 active { 0.06f, 0.06f, 0.07f, 0.95f };
};

// The styles used by every GUI element. Edit it through GUI::GetSkin()
struct GUISkin
{
    GUIStyle box;

    GUIStyle button {
        { 0.22f, 0.22f, 0.26f, 0.95f },     // normal
        { 0.30f, 0.30f, 0.36f, 0.95f },     // hover
        { 0.14f, 0.14f, 0.17f, 1.00f }      // active (pressed)
    };
};

}

#endif
