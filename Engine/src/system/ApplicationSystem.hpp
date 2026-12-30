#ifndef DTENGINE_APPLICATIONSYSTEM_H
#define DTENGINE_APPLICATIONSYSTEM_H

#include "system/InternalSystem.hpp"

#include <DTEngine/ApplicationManager.hpp>

#include <string>

namespace DTEngine
{

class ApplicationSystem : public InternalSystem
{
friend class SystemRegistry;
friend class Engine;

public:
    ~ApplicationSystem();
    ApplicationSystem(const ApplicationInfo& _info);

public:
    // Read by the Engine at the top of each frame: the frame that requested
    // it still runs to the end
    void RequestQuit();
    bool IsQuitRequested() const;

    // Quit requested, or the main loop already ended (e.g. window closed)
    bool IsQuitting() const;

    const ApplicationInfo& GetInfo() const;

    bool OpenURL(const std::string& url) const;

protected:
    bool Init() override;

private:
    // Called by the Engine once the main loop ends, whatever ended it
    void BeginShutdown();

private:
    ApplicationInfo info;

    bool quitRequested = false;
    bool shuttingDown = false;
};

}

#endif
