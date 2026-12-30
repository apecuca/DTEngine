#include <DTEngine/ScreenManager.hpp>

#include <DTEngine/Utils.hpp>
#include "system/SystemRegistry.hpp"
#include "system/RenderingSystem.hpp"

using namespace DTEngine;

Vector2 ScreenManager::GetScreenSize()
{
    RenderingSystem* rendering = SystemRegistry::GetSystem<RenderingSystem>();
    return rendering ? rendering->GetWindowSize() : Vector2(0.0f, 0.0f);
}

float ScreenManager::GetScreenWidth()
{
    return GetScreenSize().x;
}

float ScreenManager::GetScreenHeight()
{
    return GetScreenSize().y;
}
