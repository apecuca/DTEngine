#include "system/ApplicationSystem.hpp"

#include <algorithm>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

using namespace DTEngine;

namespace
{

// url starts with one of the schemes OpenURL accepts (case-insensitive).
// Anything else (a path, file://, a custom protocol) is refused so OpenURL
// can't be used to run local files
bool HasAllowedScheme(const std::string& url)
{
    static const char* allowed[] = { "http://", "https://", "mailto:" };

    for (const char* scheme : allowed) {
        const std::string prefix(scheme);
        if (url.size() <= prefix.size())
            continue;

        bool match = std::equal(prefix.begin(), prefix.end(), url.begin(),
            [](char a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) ==
                       std::tolower(static_cast<unsigned char>(b));
            });

        if (match)
            return true;
    }

    return false;
}

}

ApplicationSystem::~ApplicationSystem()
{
    //
}

ApplicationSystem::ApplicationSystem(const ApplicationInfo& _info) :
    info(_info)
{
    //
}

bool ApplicationSystem::Init()
{
    return true;
}

void ApplicationSystem::RequestQuit()
{
    quitRequested = true;
}

bool ApplicationSystem::IsQuitRequested() const
{
    return quitRequested;
}

bool ApplicationSystem::IsQuitting() const
{
    return quitRequested || shuttingDown;
}

void ApplicationSystem::BeginShutdown()
{
    shuttingDown = true;
}

const ApplicationInfo& ApplicationSystem::GetInfo() const
{
    return info;
}

bool ApplicationSystem::OpenURL(const std::string& url) const
{
    if (!HasAllowedScheme(url))
        return false;

#ifdef _WIN32
    // The engine's strings are UTF-8; the wide API avoids the system codepage
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, url.c_str(), -1, nullptr, 0);
    if (len <= 0)
        return false;

    std::wstring wide(static_cast<std::size_t>(len), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, url.c_str(), -1, wide.data(), len) <= 0)
        return false;

    // ShellExecute returns a value greater than 32 on success
    HINSTANCE result = ShellExecuteW(nullptr, L"open", wide.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<INT_PTR>(result) > 32;
#else
    return false;
#endif
}
