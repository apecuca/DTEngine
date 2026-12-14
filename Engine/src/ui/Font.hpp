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

// A TrueType font rasterized at one pixel height into a glyph atlas, for the
// GUI. Covers ASCII (32-126) and Latin-1 (160-255); other characters are
// skipped. Owns a GL texture: create and destroy it while the context is alive
class Font
{
public:
    ~Font();

    // Throws if the data is not a usable TrueType font
    Font(std::vector<unsigned char> ttfData, float pixelHeight);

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
    float GetPixelHeight() const { return pixelHeight; }

    // Distance from the baseline to the top of the tallest glyphs (positive)
    float GetAscent() const { return ascent; }

    // Distance from the baseline to the bottom of the lowest glyphs (negative)
    float GetDescent() const { return descent; }

    // Baseline to baseline distance between two lines
    float GetLineHeight() const { return ascent - descent + lineGap; }

    // Horizontal adjustment between two consecutive characters (usually <= 0)
    float GetKerning(std::uint32_t previous, std::uint32_t codepoint) const;

    // Width of one line of UTF-8 text (no '\n' in it), kerning included
    float MeasureLine(std::string_view line) const;

    // Size of a block of UTF-8 text: widest line by the height of all lines,
    // from the top of the first to the bottom of the last. {0, 0} if empty
    Vector2 CalcTextSize(std::string_view text) const;

    // Fills the quad of a character drawn with its pen at (penX, baselineY)
    // and moves penX by its advance. False, and nothing moves, if the font
    // has no glyph for it
    bool BuildGlyphQuad(std::uint32_t codepoint, float& penX, float baselineY, GlyphQuad& quad) const;

private:
    // Index in 'glyphs', or -1 when the character has no glyph
    int GlyphIndex(std::uint32_t codepoint) const;

private:
    static constexpr std::uint32_t ASCII_FIRST = 32, ASCII_COUNT = 95;      // ' ' .. '~'
    static constexpr std::uint32_t LATIN1_FIRST = 160, LATIN1_COUNT = 96;   // NBSP .. 'ÿ'
    static constexpr std::size_t GLYPH_COUNT = ASCII_COUNT + LATIN1_COUNT;

    // Kept alive: stbtt_fontinfo points into it (kerning lookups)
    std::vector<unsigned char> ttf;
    stbtt_fontinfo info {};

    float pixelHeight = 0.0f;
    float scale = 0.0f;         // font units to pixels
    float ascent = 0.0f, descent = 0.0f, lineGap = 0.0f;

    std::array<stbtt_packedchar, GLYPH_COUNT> glyphs {};
    std::array<bool, GLYPH_COUNT> hasGlyph {};

    int atlasWidth = 0, atlasHeight = 0;
    unsigned int texId = 0;
};

}

#endif
