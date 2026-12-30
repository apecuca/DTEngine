#ifndef DTENGINE_APPLICATIONMANAGER_H
#define DTENGINE_APPLICATIONMANAGER_H

//
// This class serves as a communication interface
// with the internal application system
//

#include <string>

namespace DTEngine
{

// Passed to the Engine's constructor. Fixed for the whole run
struct ApplicationInfo
{
    // Also used as the window title
    std::string productName = "DTEngine Game";
    std::string version = "0.1.0";
};

class ApplicationManager final
{

public:
    // Requests the application to quit. The current frame still runs to the
    // end; then every component gets OnApplicationQuit, followed by the
    // usual OnDestroy as the world is unloaded
    static void Quit();

    // True from the Quit() call (or the window being closed) until the
    // process exits, OnApplicationQuit and OnDestroy included
    static bool IsQuitting();

    static std::string GetProductName();
    static std::string GetVersion();

    // Opens url with the system's default handler (e.g. the browser).
    // Only http://, https:// and mailto: are accepted, so it can't be used
    // to run local files. Returns false if refused or if it failed
    static bool OpenURL(const std::string& url);

private:
    ~ApplicationManager() = default;
    ApplicationManager() = default;

};

}

#endif
