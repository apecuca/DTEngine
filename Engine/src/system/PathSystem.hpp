#ifndef DTENGINE_PATHSYSTEM_H
#define DTENGINE_PATHSYSTEM_H

#include "system/InternalSystem.hpp"

#include <string>
#include <vector>

namespace DTEngine
{

struct ImageData
{
public:
    ~ImageData();
    ImageData() = default;

    ImageData(const ImageData&) = delete;
    ImageData& operator=(const ImageData&) = delete;

    ImageData(ImageData&& other) noexcept;

    ImageData& operator=(ImageData&& other) noexcept;

public:
    unsigned char* data = nullptr;
    int width = 0;
    int height = 0;
    int channels = 0;
};

class PathSystem : InternalSystem
{
friend class SystemRegistry;

public:
    ~PathSystem();
    PathSystem(const std::string& assetsPath, const std::string& resourcesPath);

public:
    void SetAssetsPath(const std::string& path);
    std::string GetAssetsPath() const;

    void SetResourcesPath(const std::string& path);
    std::string GetResourcesPath() const;

    std::string GetFileContents(const std::string& path) const;
    ImageData GetImageContent(const std::string& path) const;

    // Raw bytes of a file (e.g. a font). GetFileContents opens in text
    // mode, which corrupts binary data on Windows
    std::vector<unsigned char> GetBinaryContents(const std::string& path) const;

protected:
    bool Init() override;

private:
    // Relative paths are resolved against the executable's directory, not the
    // working directory, so the game finds its files wherever it's launched from
    static std::string ResolvePath(const std::string& path);

private:
    std::string assetsPath;
    std::string resourcesPath;

};

}

#endif