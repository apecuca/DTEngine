#ifndef DTENGINE_UTF8_H
#define DTENGINE_UTF8_H

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace DTEngine
{

// Replacement character, returned for malformed input. Fonts have no glyph
// for it, so text drawing simply skips it
inline constexpr std::uint32_t UTF8_INVALID = 0xFFFD;

// Decodes the code point starting at text[i] and moves i past it.
// Returns false at the end of the text. A malformed sequence yields
// UTF8_INVALID and advances one byte, so decoding always makes progress
inline bool NextCodepoint(std::string_view text, std::size_t& i, std::uint32_t& codepoint)
{
    if (i >= text.size())
        return false;

    const unsigned char lead = static_cast<unsigned char>(text[i]);

    // Length and payload bits of the lead byte
    std::size_t length;
    std::uint32_t value;
    if (lead < 0x80)                { length = 1; value = lead; }
    else if ((lead & 0xE0) == 0xC0) { length = 2; value = lead & 0x1F; }
    else if ((lead & 0xF0) == 0xE0) { length = 3; value = lead & 0x0F; }
    else if ((lead & 0xF8) == 0xF0) { length = 4; value = lead & 0x07; }
    else {
        codepoint = UTF8_INVALID;
        i += 1;
        return true;
    }

    if (i + length > text.size()) {
        codepoint = UTF8_INVALID;
        i += 1;
        return true;
    }

    // Continuation bytes are 10xxxxxx
    for (std::size_t k = 1; k < length; k++) {
        const unsigned char next = static_cast<unsigned char>(text[i + k]);
        if ((next & 0xC0) != 0x80) {
            codepoint = UTF8_INVALID;
            i += 1;
            return true;
        }
        value = (value << 6) | (next & 0x3F);
    }

    // Overlong encodings, UTF-16 surrogates and values past U+10FFFF are invalid
    static constexpr std::uint32_t MIN_VALUE[5] = { 0, 0, 0x80, 0x800, 0x10000 };
    if (value < MIN_VALUE[length] || (value >= 0xD800 && value <= 0xDFFF) || value > 0x10FFFF) {
        codepoint = UTF8_INVALID;
        i += 1;
        return true;
    }

    codepoint = value;
    i += length;
    return true;
}

}

#endif
