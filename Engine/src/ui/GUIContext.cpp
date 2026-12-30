#include "ui/GUIContext.hpp"

using namespace DTEngine;

// FNV-1a 32-bit constants
constexpr GUIID FNV_OFFSET_BASIS = 2166136261u;
constexpr GUIID FNV_PRIME = 16777619u;

void GUIContext::Reset()
{
    idStack.clear();

    hotIdLastFrame = 0;
    hoverCandidate = 0;
    activeId = 0;
    activeIdAlive = false;
    idsThisFrame.clear();
}

bool GUIContext::RegisterID(GUIID id)
{
    return idsThisFrame.insert(id).second;
}

void GUIContext::KeepActiveAlive(GUIID id)
{
    if (id == activeId)
        activeIdAlive = true;
}

void GUIContext::EndFrame()
{
    hotIdLastFrame = hoverCandidate;
    hoverCandidate = 0;

    // Hidden or destroyed while pressed: nothing will ever release it
    if (!activeIdAlive)
        activeId = 0;
    activeIdAlive = false;

    idsThisFrame.clear();
}

void GUIContext::PushID(std::string_view str)
{
    idStack.push_back(Hash(str.data(), str.size(), GetSeed()));
}

void GUIContext::PushID(int value)
{
    idStack.push_back(Hash(&value, sizeof(value), GetSeed()));
}

void GUIContext::PopID()
{
    if (!idStack.empty())
        idStack.pop_back();
}

GUIID GUIContext::GetID(std::string_view key) const
{
    return Hash(key.data(), key.size(), GetSeed());
}

GUIID GUIContext::GetAutoID(std::uint32_t n) const
{
    // Seeded by a fixed tag first, so an automatic ID doesn't equal the ID
    // of a widget whose key happens to be the same bytes
    static constexpr char AUTO_TAG[] = "#auto";
    GUIID tagged = Hash(AUTO_TAG, sizeof(AUTO_TAG) - 1, GetSeed());
    return Hash(&n, sizeof(n), tagged);
}

void GUIContext::TruncateIDStack(std::size_t size)
{
    if (idStack.size() > size)
        idStack.resize(size);
}

GUIID GUIContext::Hash(const void* data, std::size_t size, GUIID seed)
{
    const unsigned char* bytes = static_cast<const unsigned char*>(data);

    GUIID hash = FNV_OFFSET_BASIS ^ seed;
    for (std::size_t i = 0; i < size; i++) {
        hash ^= bytes[i];
        hash *= FNV_PRIME;
    }

    return hash;
}

GUIID GUIContext::GetSeed() const
{
    return idStack.empty() ? 0u : idStack.back();
}
