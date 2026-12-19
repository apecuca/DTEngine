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

// Point of a container a rect is attached to by GUI::Anchored; the same
// point of the rect is placed there (UpperLeft touches the corner,
// MiddleCenter centers, LowerRight touches the opposite corner)
enum class Anchor
{
    UpperLeft,  UpperCenter,  UpperRight,
    MiddleLeft, MiddleCenter, MiddleRight,
    LowerLeft,  LowerCenter,  LowerRight
};

// A length in pixels or in percent of the container, along the axis it's used
// on. A plain number is pixels (200 = 200 px); Pct(30) or 30_pct (namespace
// DTEngine::GUILiterals) is a percentage. Default constructed it's automatic,
// whose meaning depends on the call (see GUI::Anchored and GUILayoutOptions)
struct GUILength
{
    enum class Unit { Auto, Pixels, Percent };

    float value = 0.0f;
    Unit unit = Unit::Auto;

    constexpr GUILength() = default;
    constexpr GUILength(float pixels) : value(pixels), unit(Unit::Pixels) {}
    constexpr GUILength(float _value, Unit _unit) : value(_value), unit(_unit) {}

    constexpr bool IsAuto() const { return unit == Unit::Auto; }

    // In pixels, for a container available pixels long; Auto gives autoValue
    constexpr float Resolve(float available, float autoValue) const
    {
        switch (unit) {
            case Unit::Pixels:  return value;
            case Unit::Percent: return available * value / 100.0f;
            default:            return autoValue;
        }
    }
};

constexpr GUILength Px(float pixels) { return GUILength(pixels, GUILength::Unit::Pixels); }
constexpr GUILength Pct(float percent) { return GUILength(percent, GUILength::Unit::Percent); }

// using namespace DTEngine::GUILiterals; then 200_px, 30_pct, 12.5_pct
namespace GUILiterals
{
    constexpr GUILength operator""_px(long double value) { return Px((float)value); }
    constexpr GUILength operator""_px(unsigned long long value) { return Px((float)value); }
    constexpr GUILength operator""_pct(long double value) { return Pct((float)value); }
    constexpr GUILength operator""_pct(unsigned long long value) { return Pct((float)value); }
}

// 9-slice borders of a sprite, in texture pixels. The corners keep their
// size, the edges stretch along one axis and the center along both, so a
// framed sprite fits any rect without distorting its frame. All zero
// stretches the whole image
struct GUIBorder
{
    float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f;
};

// Look of one kind of GUI element. Colors are RGBA in [0, 1]
struct GUIStyle
{
    // Background color per interaction state (used when there's no sprite)
    Vector4 normal { 0.10f, 0.10f, 0.12f, 0.85f };
    Vector4 hover  { 0.16f, 0.16f, 0.19f, 0.90f };
    Vector4 active { 0.06f, 0.06f, 0.07f, 0.95f };

    // Font index from RenderingManager::LoadFont (0 = the engine's default font)
    int font = 0;

    // Text height in pixels; any value works with the same font.
    // 0 = the font's default size (the one given to LoadFont)
    float fontSize = 0.0f;
    Vector4 textColor { 1.0f, 1.0f, 1.0f, 1.0f };
    TextAnchor alignment = TextAnchor::MiddleCenter;

    // Space in pixels kept between the rect's edges and its text
    float padding = 6.0f;

    // Background sprite per state (index from RenderingManager::LoadSprite),
    // drawn instead of the state's color and untinted by it (GUI::SetColor
    // and GUI::SetEnabled still apply). A state without its own sprite (-1)
    // uses normalSprite; with no normalSprite the colors are drawn. A widget
    // part with a sprite catches the mouse only on the sprite's opaque pixels.
    // Read by Button, Toggle (box and check), HorizontalSlider (track and
    // thumb) and ProgressBar (track and fill, normalSprite only)
    int normalSprite = -1;
    int hoverSprite = -1;
    int activeSprite = -1;      // pressed (thumb: dragged)
    GUIBorder border {};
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

    // Background colors (or sprites): the check box. textColor: the label.
    // The padding separates the box from the rect's left edge and sizes it
    // (box side = rect height - 2 x padding)
    GUIStyle toggle {
        .normal = { 0.22f, 0.22f, 0.26f, 0.95f },
        .hover  = { 0.30f, 0.30f, 0.36f, 0.95f },
        .active = { 0.14f, 0.14f, 0.17f, 1.00f },
        .alignment = TextAnchor::MiddleLeft
    };

    // The check mark, drawn while the toggle is on. A color fills a square
    // inset 25% into the box; a sprite covers the whole box (its art brings
    // its own margin)
    GUIStyle toggleCheck {
        .normal = { 1.0f, 1.0f, 1.0f, 1.0f },
        .hover  = { 1.0f, 1.0f, 1.0f, 1.0f },
        .active = { 1.0f, 1.0f, 1.0f, 1.0f }
    };

    // The track, over the whole rect (normal and hover; no text)
    GUIStyle slider {
        .normal = { 0.08f, 0.08f, 0.10f, 0.90f },
        .hover  = { 0.11f, 0.11f, 0.13f, 0.90f }
    };

    // The handle; active while it's being dragged. Square, unless it has a
    // normalSprite: then as tall as the slider and as wide as the sprite's
    // aspect ratio gives
    GUIStyle sliderThumb {
        .normal = { 0.36f, 0.36f, 0.42f, 1.00f },
        .hover  = { 0.46f, 0.46f, 0.54f, 1.00f },
        .active = { 0.56f, 0.56f, 0.66f, 1.00f }
    };

    // ProgressBar track (no states: only normal, or normalSprite). Its padding
    // insets the fill area, like Unity's Fill Area (0 = the fill touches the edges)
    GUIStyle progressBar {
        .normal = { 0.08f, 0.08f, 0.10f, 0.90f },
        .padding = 2.0f
    };

    // ProgressBar fill, as wide as the value's fraction of the fill area.
    // Only normal (or normalSprite, 9-sliced into the filled width)
    GUIStyle progressBarFill {
        .normal = { 0.30f, 0.60f, 0.95f, 1.00f }
    };

    // Background of GUILayout::BeginVertical/BeginHorizontal(style), like
    // Unity's GUI.skin.box. No states: only normal (or normalSprite, 9-sliced
    // by border). The padding insets the group's contents
    GUIStyle box {
        .normal = { 0.10f, 0.10f, 0.12f, 0.85f },
        .padding = 6.0f
    };

    // Pixels between consecutive GUILayout items (and groups), along the group's axis
    float layoutSpacing = 4.0f;
};

}

#endif
