#include "ui/Font.hpp"

#include "ui/Utf8.hpp"

#include "glad/glad.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

using namespace DTEngine;

namespace
{

// Each glyph is rasterized at 2x2 its size and filtered down: sharper text
// at fractional positions, at four times the atlas area
constexpr unsigned int OVERSAMPLE = 2;

// Atlas sizes tried in order until every glyph fits
constexpr int ATLAS_SIZES[] = { 512, 1024, 2048 };

}

Font::~Font()
{
    glDeleteTextures(1, &texId);
}

Font::Font(std::vector<unsigned char> ttfData, float _pixelHeight) :
    ttf(std::move(ttfData)), pixelHeight(_pixelHeight)
{
    const int offset = ttf.empty() ? -1 : stbtt_GetFontOffsetForIndex(ttf.data(), 0);
    if (offset < 0 || !stbtt_InitFont(&info, ttf.data(), offset))
        throw std::runtime_error("Font: not a usable TrueType font");

    if (pixelHeight <= 0.0f)
        throw std::runtime_error("Font: pixel height must be positive");

    // Same scale stbtt_PackFontRanges uses for a positive font size
    scale = stbtt_ScaleForPixelHeight(&info, pixelHeight);

    int rawAscent = 0, rawDescent = 0, rawLineGap = 0;
    stbtt_GetFontVMetrics(&info, &rawAscent, &rawDescent, &rawLineGap);
    ascent = rawAscent * scale;
    descent = rawDescent * scale;
    lineGap = rawLineGap * scale;

    // Characters the font lacks would be packed as its "missing" box: skip them instead
    for (std::size_t i = 0; i < GLYPH_COUNT; i++) {
        std::uint32_t codepoint = (i < ASCII_COUNT) ? ASCII_FIRST + (std::uint32_t)i
                                                    : LATIN1_FIRST + (std::uint32_t)(i - ASCII_COUNT);
        hasGlyph[i] = stbtt_FindGlyphIndex(&info, (int)codepoint) != 0;
    }

    // Pack both ranges into the smallest atlas that holds them
    std::vector<unsigned char> coverage;
    for (int size : ATLAS_SIZES) {
        coverage.assign((std::size_t)size * size, 0);

        stbtt_pack_context packer;
        if (!stbtt_PackBegin(&packer, coverage.data(), size, size, 0, 1, nullptr))
            continue;
        stbtt_PackSetOversampling(&packer, OVERSAMPLE, OVERSAMPLE);

        stbtt_pack_range ranges[2] = {};
        ranges[0].font_size = pixelHeight;
        ranges[0].first_unicode_codepoint_in_range = (int)ASCII_FIRST;
        ranges[0].num_chars = (int)ASCII_COUNT;
        ranges[0].chardata_for_range = glyphs.data();
        ranges[1].font_size = pixelHeight;
        ranges[1].first_unicode_codepoint_in_range = (int)LATIN1_FIRST;
        ranges[1].num_chars = (int)LATIN1_COUNT;
        ranges[1].chardata_for_range = glyphs.data() + ASCII_COUNT;

        const int packed = stbtt_PackFontRanges(&packer, ttf.data(), 0, ranges, 2);
        stbtt_PackEnd(&packer);

        if (packed) {
            atlasWidth = atlasHeight = size;
            break;
        }
    }

    if (atlasWidth == 0)
        throw std::runtime_error("Font: glyphs don't fit a 2048x2048 atlas at "
                                 + std::to_string(pixelHeight) + "px");

    // White with the coverage as alpha: the GUI shader (texture * color)
    // draws text with the same path as images
    std::vector<unsigned char> rgba(coverage.size() * 4);
    for (std::size_t i = 0; i < coverage.size(); i++) {
        rgba[i * 4 + 0] = 255;
        rgba[i * 4 + 1] = 255;
        rgba[i * 4 + 2] = 255;
        rgba[i * 4 + 3] = coverage[i];
    }

    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    // Linear: the oversampled glyphs rely on filtering
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, atlasWidth, atlasHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

int Font::GlyphIndex(std::uint32_t codepoint) const
{
    int index = -1;
    if (codepoint >= ASCII_FIRST && codepoint < ASCII_FIRST + ASCII_COUNT)
        index = (int)(codepoint - ASCII_FIRST);
    else if (codepoint >= LATIN1_FIRST && codepoint < LATIN1_FIRST + LATIN1_COUNT)
        index = (int)(ASCII_COUNT + codepoint - LATIN1_FIRST);

    return (index >= 0 && hasGlyph[index]) ? index : -1;
}

float Font::GetKerning(std::uint32_t previous, std::uint32_t codepoint) const
{
    return stbtt_GetCodepointKernAdvance(&info, (int)previous, (int)codepoint) * scale;
}

float Font::MeasureLine(std::string_view line) const
{
    float width = 0.0f;
    std::uint32_t previous = 0;

    std::size_t i = 0;
    std::uint32_t codepoint = 0;
    while (NextCodepoint(line, i, codepoint)) {
        int index = GlyphIndex(codepoint);
        if (index < 0)
            continue;

        if (previous != 0)
            width += GetKerning(previous, codepoint);
        width += glyphs[index].xadvance;
        previous = codepoint;
    }

    return width;
}

Vector2 Font::CalcTextSize(std::string_view text) const
{
    if (text.empty())
        return Vector2(0.0f, 0.0f);

    float width = 0.0f;
    int lines = 0;

    std::size_t start = 0;
    while (true) {
        std::size_t end = text.find('\n', start);
        std::string_view line = text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);

        width = std::max(width, MeasureLine(line));
        lines++;

        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }

    // Line spacing between lines; the last one only needs its glyph extent
    float height = (lines - 1) * GetLineHeight() + (ascent - descent);
    return Vector2(width, height);
}

bool Font::BuildGlyphQuad(std::uint32_t codepoint, float& penX, float baselineY, GlyphQuad& quad) const
{
    int index = GlyphIndex(codepoint);
    if (index < 0)
        return false;

    // Not snapped to whole pixels: the oversampled atlas handles fractional positions
    float x = penX, y = baselineY;
    stbtt_aligned_quad q;
    stbtt_GetPackedQuad(glyphs.data(), atlasWidth, atlasHeight, index, &x, &y, &q, 0);

    quad.rect = Rect{ q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0 };
    quad.uvTopLeft = Vector2(q.s0, q.t0);
    quad.uvBottomRight = Vector2(q.s1, q.t1);

    penX = x;
    return true;
}
