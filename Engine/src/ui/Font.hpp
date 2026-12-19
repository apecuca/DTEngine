#ifndef DTENGINE_FONT_H
#define DTENGINE_FONT_H

#include <DTEngine/Utils.hpp>

#include "stb_truetype.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace DTEngine
{

// A TrueType font for the GUI, drawable at any pixel size from one atlas of
// signed distance fields (SDF): each glyph is stored once, at SDF_BASE_SIZE,
// as the distance to its outline, and the GUI shader turns that back into a
// sharp edge at whatever scale it is drawn. Covers ASCII (32-126) and
// Latin-1 (160-255); other characters are skipped. Owns a GL texture (R8,
// distance in red): create and destroy it while the context is alive
class Font
{
public:
    ~Font();

    // defaultSize: pixel height used when a style doesn't ask for one
    // (GUIStyle::fontSize = 0). Throws if the data is not a usable TrueType font
    Font(std::vector<unsigned char> ttfData, float defaultSize);

    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;

public:
    // Where a glyph goes on screen (window pixels) and where it is in the atlas
    struct GlyphQuad
    {
        Rect rect;
        Vector2 uvTopLeft;
        Vector2 uvBottomRight;
    };

    unsigned int GetTexId() const { return texId; }
    float GetDefaultSize() const { return defaultSize; }

    // Every measure below is for text 'size' pixels tall (the same meaning
    // as the old fixed pixel height) and scales linearly with it

    // Distance from the baseline to the top of the tallest glyphs (positive)
    float GetAscent(float size) const { return ascent * Scale(size); }

    // Distance from the baseline to the bottom of the lowest glyphs (negative)
    float GetDescent(float size) const { return descent * Scale(size); }

    // Baseline to baseline distance between two lines
    float GetLineHeight(float size) const { return (ascent - descent + lineGap) * Scale(size); }

    // Horizontal adjustment between two consecutive characters (usually <= 0)
    float GetKerning(std::uint32_t previous, std::uint32_t codepoint, float size) const;

    // Width of one line of UTF-8 text (no '\n' in it), kerning included
    float MeasureLine(std::string_view line, float size) const;

    // Size of a block of UTF-8 text: widest line by the height of all lines,
    // from the top of the first to the bottom of the last. {0, 0} if empty
    Vector2 CalcTextSize(std::string_view text, float size) const;

    // Fills the quad of a character drawn with its pen at (penX, baselineY)
    // and moves penX by its advance. False, and nothing moves, if the font
    // has no glyph for it. Glyphs with no shape (spaces) get an empty rect
    bool BuildGlyphQuad(std::uint32_t codepoint, float& penX, float baselineY, float size, GlyphQuad& quad) const;

public:
    // Pixel height the distance fields are rasterized at. Bigger keeps large
    // text crisper (corners), at a bigger atlas
    static constexpr float SDF_BASE_SIZE = 48.0f;

    // How far (base pixels) the field reaches outside each outline. Must
    // cover the shader's antialiasing ramp at the smallest sizes in use
    static constexpr int SDF_PADDING = 6;

private:
    // Font units to pixels for text 'size' pixels tall
    float Scale(float size) const { return unitsToPixelsPerSize * size; }

    // Index in 'glyphs', or -1 when the character has no glyph
    int GlyphIndex(std::uint32_t codepoint) const;

private:
    static constexpr std::uint32_t ASCII_FIRST = 32, ASCII_COUNT = 95;      // ' ' .. '~'
    static constexpr std::uint32_t LATIN1_FIRST = 160, LATIN1_COUNT = 96;   // NBSP .. 'ÿ'
    static constexpr std::size_t GLYPH_COUNT = ASCII_COUNT + LATIN1_COUNT;

    // One glyph's distance field in the atlas. Offsets and size are in
    // pixels at SDF_BASE_SIZE; the advance is in font units
    struct Glyph
    {
        bool exists = false;
        int advance = 0;
        float xoff = 0.0f, yoff = 0.0f;     // top-left of the field from the pen, Y down
        int width = 0, height = 0;          // 0 for glyphs with no shape (spaces)
        int atlasX = 0, atlasY = 0;
    };

    // Kept alive: stbtt_fontinfo points into it (kerning lookups)
    std::vector<unsigned char> ttf;
    stbtt_fontinfo info {};

    float defaultSize = 0.0f;

    // stbtt_ScaleForPixelHeight(size) == unitsToPixelsPerSize * size
    float unitsToPixelsPerSize = 0.0f;

    // Vertical metrics in font units
    float ascent = 0.0f, descent = 0.0f, lineGap = 0.0f;

    std::array<Glyph, GLYPH_COUNT> glyphs {};

    int atlasWidth = 0, atlasHeight = 0;
    unsigned int texId = 0;
};

}

#endif
