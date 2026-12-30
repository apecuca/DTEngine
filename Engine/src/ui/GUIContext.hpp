#ifndef DTENGINE_GUICONTEXT_H
#define DTENGINE_GUICONTEXT_H

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace DTEngine
{

// Stable identifier of an immediate-mode widget across frames.
// 0 means "no widget"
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

    // ID of 'key' (a widget's explicit id, or its text) in the current scope
    GUIID GetID(std::string_view key) const;

    // ID of the n-th widget without a key (no text, no explicit id) in the
    // current scope. Stable only while the same widgets are drawn in the same order
    GUIID GetAutoID(std::uint32_t n) const;

    std::size_t GetIDStackSize() const { return idStack.size(); }

    // Drops entries above 'size' (restores a scope left unbalanced)
    void TruncateIDStack(std::size_t size);

    // False if the ID was already used this frame (two widgets would share
    // their state)
    bool RegisterID(GUIID id);

    //
    // Interaction. "Hot" = under the mouse, "active" = being pressed.
    // Hover is resolved one frame late: every widget under the mouse becomes
    // the candidate in draw order, so the last drawn (topmost) one wins
    //

    void SetHoverCandidate(GUIID id) { hoverCandidate = id; hoverSerial++; }

    // Changes on every SetHoverCandidate: compared across a span of calls, it
    // tells whether anything drawn in between claimed the mouse
    std::uint32_t GetHoverSerial() const { return hoverSerial; }
    bool IsHot(GUIID id) const { return id != 0 && id == hotIdLastFrame; }

    GUIID GetActive() const { return activeId; }
    void SetActive(GUIID id) { activeId = id; activeIdAlive = true; }
    void ClearActive() { activeId = 0; }

    // The active widget calls this each frame it is drawn; an active widget
    // that stops being drawn is released at EndFrame
    void KeepActiveAlive(GUIID id);

    // Promotes the hover candidate and releases a dead active widget
    void EndFrame();

public:
    // Hover candidate of elements that block the widgets under them
    // without being widgets themselves (e.g. GUI::Image)
    static constexpr GUIID BLOCKING_ID = 0xFFFFFFFFu;

public:
    // FNV-1a, seeded so nested scopes produce different hashes
    static GUIID Hash(const void* data, std::size_t size, GUIID seed);

private:
    GUIID GetSeed() const;

private:
    std::vector<GUIID> idStack;

    GUIID hotIdLastFrame = 0;
    GUIID hoverCandidate = 0;
    std::uint32_t hoverSerial = 0;
    GUIID activeId = 0;
    bool activeIdAlive = false;

    std::unordered_set<GUIID> idsThisFrame;
};

}

#endif
