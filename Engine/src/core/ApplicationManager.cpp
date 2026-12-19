#include <DTEngine/ApplicationManager.hpp>

#include "system/SystemRegistry.hpp"
#include "system/ApplicationSystem.hpp"

using namespace DTEngine;

void ApplicationManager::Quit()
{
    ApplicationSystem* app = SystemRegistry::GetSystem<ApplicationSystem>();
    if (app != nullptr)
        app->RequestQuit();
}

bool ApplicationManager::IsQuitting()
{
    // No system: the registry is already gone, so the process is ending
    ApplicationSystem* app = SystemRegistry::GetSystem<ApplicationSystem>();
    return app == nullptr || app->IsQuitting();
}

std::string ApplicationManager::GetProductName()
{
    ApplicationSystem* app = SystemRegistry::GetSystem<ApplicationSystem>();
    return app ? app->GetInfo().productName : std::string();
}

std::string ApplicationManager::GetVersion()
{
    ApplicationSystem* app = SystemRegistry::GetSystem<ApplicationSystem>();
    return app ? app->GetInfo().version : std::string();
}

bool ApplicationManager::OpenURL(const std::string& url)
{
    ApplicationSystem* app = SystemRegistry::GetSystem<ApplicationSystem>();
    return app != nullptr && app->OpenURL(url);
}
