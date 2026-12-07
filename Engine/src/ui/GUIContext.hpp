#ifndef DTENGINE_GUICONTEXT_H
#define DTENGINE_GUICONTEXT_H

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace DTEngine
{

// Stable identifier of an immediate-mode widget across frames
using GUIID = std::uint32_t;

// Per-frame and cross-frame state of the immediate-mode GUI.
// Owned by the UISystem; it knows nothing about the engine or GL
class GUIContext
{
public:
    // Clears every stack and all cross-frame state (e.g. on LoadWorld)
    void Reset();

    //
    // ID stack. Every widget ID is hashed on top of the current seed,
    // so equal labels in different scopes don't collide
    //

    void PushID(std::string_view str);
    void PushID(int value);
    void PopID();

    // ImGui conventions: "Play##menu" hashes the whole label but displays
    // "Play"; "Play###menu" hashes only "###menu", so the visible text can
    // change without changing the ID
    GUIID GetID(std::string_view label) const;

    std::size_t GetIDStackSize() const { return idStack.size(); }

    // Drops entries above 'size' (restores a scope left unbalanced)
    void TruncateIDStack(std::size_t size);

public:
    // FNV-1a, seeded so nested scopes produce different hashes
    static GUIID Hash(const void* data, std::size_t size, GUIID seed);

    // Part of the label that is shown: everything before the first "##"
    static std::string_view GetDisplayText(std::string_view label);

private:
    GUIID GetSeed() const;

private:
    std::vector<GUIID> idStack;
};

}

#endif
