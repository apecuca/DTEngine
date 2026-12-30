#include "ui/Font.hpp"

#include "ui/Utf8.hpp"

#include "glad/glad.h"
#include "stb_rect_pack.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

using namespace DTEngine;

namespace
{

// Atlas sizes tried in order until every glyph fits
constexpr int ATLAS_SIZES[] = { 512, 1024, 2048 };

// Empty texels between neighbouring fields, so linear filtering at a
// glyph's border never picks up the next one
constexpr int ATLAS_GAP = 1;

// Field value on the outline: inside is above it, outside below. The GUI
// shader (ui.frag) puts the edge at 0.5, i.e. this value / 255
constexpr unsigned char SDF_ON_EDGE = 128;

}

Font::~Font()
{
    glDeleteTextures(1, &texId);
}

Font::Font(std::vector<unsigned char> ttfData, float _defaultSize) :
    ttf(std::move(ttfData)), defaultSize(_defaultSize)
{
    const int offset = ttf.empty() ? -1 : stbtt_GetFontOffsetForIndex(ttf.data(), 0);
    if (offset < 0 || !stbtt_InitFont(&info, ttf.data(), offset))
        throw std::runtime_error("Font: not a usable TrueType font");

    if (defaultSize <= 0.0f)
        throw std::runtime_error("Font: default size must be positive");

    // ScaleForPixelHeight is linear in the size: keep the factor for 1 px
    unitsToPixelsPerSize = stbtt_ScaleForPixelHeight(&info, 1.0f);

    int rawAscent = 0, rawDescent = 0, rawLineGap = 0;
    stbtt_GetFontVMetrics(&info, &rawAscent, &rawDescent, &rawLineGap);
    ascent = (float)rawAscent;
    descent = (float)rawDescent;
    lineGap = (float)rawLineGap;

    // Rasterize every distance field at the base size. The field falls from
    // SDF_ON_EDGE on the outline to 0 at SDF_PADDING pixels outside it
    const float baseScale = Scale(SDF_BASE_SIZE);
    const float pixelDistScale = (float)SDF_ON_EDGE / (float)SDF_PADDING;

    std::vector<std::vector<unsigned char>> fields(GLYPH_COUNT);
    std::vector<stbrp_rect> rects;
    rects.reserve(GLYPH_COUNT);

    for (std::size_t i = 0; i < GLYPH_COUNT; i++) {
        const int codepoint = (i < ASCII_COUNT) ? (int)(ASCII_FIRST + i)
                                                : (int)(LATIN1_FIRST + (i - ASCII_COUNT));

        // Characters the font lacks would come out as its "missing" box: skip them instead
        if (stbtt_FindGlyphIndex(&info, codepoint) == 0)
            continue;

        Glyph& glyph = glyphs[i];
        glyph.exists = true;

        int advance = 0, leftSideBearing = 0;
        stbtt_GetCodepointHMetrics(&info, codepoint, &advance, &leftSideBearing);
        glyph.advance = advance;

        int width = 0, height = 0, xoff = 0, yoff = 0;
        unsigned char* field = stbtt_GetCodepointSDF(&info, baseScale, codepoint, SDF_PADDING, SDF_ON_EDGE,
                                                     pixelDistScale, &width, &height, &xoff, &yoff);
        if (field == nullptr)
            continue;   // no shape (space): only the advance matters

        fields[i].assign(field, field + (std::size_t)width * height);
        stbtt_FreeSDF(field, nullptr);

        glyph.width = width;
        glyph.height = height;
        glyph.xoff = (float)xoff;
        glyph.yoff = (float)yoff;

        stbrp_rect rect {};
        rect.id = (int)i;
        rect.w = (stbrp_coord)(width + ATLAS_GAP);
        rect.h = (stbrp_coord)(height + ATLAS_GAP);
        rects.push_back(rect);
    }

    // Pack the fields into the smallest atlas that holds them all
    for (int size : ATLAS_SIZES) {
        std::vector<stbrp_node> nodes((std::size_t)size);
        stbrp_context packer;
        stbrp_init_target(&packer, size, size, nodes.data(), (int)nodes.size());

        if (stbrp_pack_rects(&packer, rects.data(), (int)rects.size())) {
            atlasWidth = atlasHeight = size;
            break;
        }
    }

    if (atlasWidth == 0)
        throw std::runtime_error("Font: glyphs don't fit a 2048x2048 atlas at "
                                 + std::to_string(SDF_BASE_SIZE) + "px");

    // Row 0 is the top of the atlas: UVs grow downwards like window pixels
    std::vector<unsigned char> atlas((std::size_t)atlasWidth * atlasHeight, 0);
    for (const stbrp_rect& rect : rects) {
        Glyph& glyph = glyphs[(std::size_t)rect.id];
        glyph.atlasX = (int)rect.x;
        glyph.atlasY = (int)rect.y;

        const std::vector<unsigned char>& field = fields[(std::size_t)rect.id];
        for (int row = 0; row < glyph.height; row++)
            std::copy_n(field.data() + (std::size_t)row * glyph.width, glyph.width,
                        atlas.data() + (std::size_t)(glyph.atlasY + row) * atlasWidth + glyph.atlasX);
    }

    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    // Linear: the shader relies on the distance being interpolated between texels
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // One byte per texel: rows aren't 4-byte aligned in general
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, atlasWidth, atlasHeight, 0, GL_RED, GL_UNSIGNED_BYTE, atlas.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
}

int Font::GlyphIndex(std::uint32_t codepoint) const
{
    int index = -1;
    if (codepoint >= ASCII_FIRST && codepoint < ASCII_FIRST + ASCII_COUNT)
        index = (int)(codepoint - ASCII_FIRST);
    else if (codepoint >= LATIN1_FIRST && codepoint < LATIN1_FIRST + LATIN1_COUNT)
        index = (int)(ASCII_COUNT + codepoint - LATIN1_FIRST);

    return (index >= 0 && glyphs[index].exists) ? index : -1;
}

float Font::GetKerning(std::uint32_t previous, std::uint32_t codepoint, float size) const
{
    return stbtt_GetCodepointKernAdvance(&info, (int)previous, (int)codepoint) * Scale(size);
}

float Font::MeasureLine(std::string_view line, float size) const
{
    const float scale = Scale(size);
    float width = 0.0f;
    std::uint32_t previous = 0;

    std::size_t i = 0;
    std::uint32_t codepoint = 0;
    while (NextCodepoint(line, i, codepoint)) {
        int index = GlyphIndex(codepoint);
        if (index < 0)
            continue;

        if (previous != 0)
            width += stbtt_GetCodepointKernAdvance(&info, (int)previous, (int)codepoint) * scale;
        width += glyphs[index].advance * scale;
        previous = codepoint;
    }

    return width;
}

Vector2 Font::CalcTextSize(std::string_view text, float size) const
{
    if (text.empty())
        return Vector2(0.0f, 0.0f);

    float width = 0.0f;
    int lines = 0;

    std::size_t start = 0;
    while (true) {
        std::size_t end = text.find('\n', start);
        std::string_view line = text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);

        width = std::max(width, MeasureLine(line, size));
        lines++;

        if (end == std::string_view::npos)
            break;
        start = end + 1;
    }

    // Line spacing between lines; the last one only needs its glyph extent
    float height = (lines - 1) * GetLineHeight(size) + (GetAscent(size) - GetDescent(size));
    return Vector2(width, height);
}

bool Font::BuildGlyphQuad(std::uint32_t codepoint, float& penX, float baselineY, float size, GlyphQuad& quad) const
{
    int index = GlyphIndex(codepoint);
    if (index < 0)
        return false;

    const Glyph& glyph = glyphs[index];

    // The field (padding included) scaled from the base size. Not snapped to
    // whole pixels: the distance field renders fractional positions cleanly
    const float k = size / SDF_BASE_SIZE;
    quad.rect = Rect{ penX + glyph.xoff * k, baselineY + glyph.yoff * k, glyph.width * k, glyph.height * k };

    const float invWidth = 1.0f / atlasWidth, invHeight = 1.0f / atlasHeight;
    quad.uvTopLeft = Vector2(glyph.atlasX * invWidth, glyph.atlasY * invHeight);
    quad.uvBottomRight = Vector2((glyph.atlasX + glyph.width) * invWidth, (glyph.atlasY + glyph.height) * invHeight);

    penX += glyph.advance * Scale(size);
    return true;
}
