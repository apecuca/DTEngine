#include "ui/GUIContext.hpp"

using namespace DTEngine;

// FNV-1a 32-bit constants
constexpr GUIID FNV_OFFSET_BASIS = 2166136261u;
constexpr GUIID FNV_PRIME = 16777619u;

void GUIContext::Reset()
{
    idStack.clear();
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

GUIID GUIContext::GetID(std::string_view label) const
{
    // "###" overrides the label: only the part from it onwards is hashed
    std::size_t overridePos = label.find("###");
    if (overridePos != std::string_view::npos)
        label = label.substr(overridePos);

    return Hash(label.data(), label.size(), GetSeed());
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

std::string_view GUIContext::GetDisplayText(std::string_view label)
{
    std::size_t hiddenPos = label.find("##");
    if (hiddenPos == std::string_view::npos)
        return label;

    return label.substr(0, hiddenPos);
}

GUIID GUIContext::GetSeed() const
{
    return idStack.empty() ? 0u : idStack.back();
}
