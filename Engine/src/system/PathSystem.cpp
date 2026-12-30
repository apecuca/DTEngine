#include "system/PathSystem.hpp"

#include "stb_image.h"

#include <fstream>
#include <stdexcept>
#include <sstream>
#include <algorithm>
#include <filesystem>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace DTEngine;

namespace
{

// Directory containing the running executable. Falls back to the working
// directory if it can't be determined
std::filesystem::path GetExecutableDir()
{
    std::filesystem::path exePath;

#ifdef _WIN32
    // GetModuleFileNameW truncates silently; grow the buffer until it fits
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;)
    {
        DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (len == 0)
            break;

        if (len < buffer.size())
        {
            buffer.resize(len);
            exePath = buffer;
            break;
        }

        buffer.resize(buffer.size() * 2);
    }
#else
    std::error_code ec;
    exePath = std::filesystem::read_symlink("/proc/self/exe", ec);
    if (ec)
        exePath.clear();
#endif

    if (exePath.empty())
        return std::filesystem::current_path();

    return exePath.parent_path();
}

}

//
// IMAGE DATA
//

ImageData::~ImageData()
{
    if (data)
    {
        stbi_image_free(data);
        data = nullptr;
    }
}

ImageData::ImageData(ImageData&& other) noexcept
{
    data = other.data;
    width = other.width;
    height = other.height;
    channels = other.channels;

    other.data = nullptr;
    other.width = 0;
    other.height = 0;
    other.channels = 0;
}

ImageData& ImageData::operator=(ImageData&& other) noexcept
{
    if (this != &other)
    {
        if (data)
            stbi_image_free(data);

        data = other.data;
        width = other.width;
        height = other.height;
        channels = other.channels;

        other.data = nullptr;
        other.width = 0;
        other.height = 0;
        other.channels = 0;
    }

    return *this;
}

//
// PATH SYSTEM
//

PathSystem::~PathSystem()
{
    //
}

PathSystem::PathSystem(const std::string& assetsPath, const std::string& resourcesPath)
{
    SetAssetsPath(assetsPath);
    SetResourcesPath(resourcesPath);
}

bool PathSystem::Init()
{
    return true;
}

std::string PathSystem::ResolvePath(const std::string& path)
{
    std::filesystem::path p(path);
    if (p.is_absolute())
        return path;

    return (GetExecutableDir() / p).lexically_normal().generic_string();
}

void PathSystem::SetAssetsPath(const std::string& path)
{
    assetsPath = ResolvePath(path);
    if (assetsPath.back() != '/')
        assetsPath += "/";
}

std::string PathSystem::GetAssetsPath() const
{
    return assetsPath;
}

void PathSystem::SetResourcesPath(const std::string& path)
{
    resourcesPath = ResolvePath(path);
    if (resourcesPath.back() != '/')
        resourcesPath += "/";
}

std::string PathSystem::GetResourcesPath() const
{
    return resourcesPath;
}

std::string PathSystem::GetFileContents(const std::string& path) const
{
    std::string content;
    std::ifstream file;

    // ensure ifstream objects can throw exceptions
    file.exceptions(std::ifstream::failbit | std::ifstream::badbit);

    try {
        // open files
        file.open(path);
        std::stringstream fileStream;
        // read file's buffer contents into streams
        fileStream << file.rdbuf();
        // close file handlers
        file.close();
        // convert stream into string
        content = fileStream.str();
    }
    catch (std::ifstream::failure& e) {
        throw std::runtime_error("File read err: " + std::string(e.what()));
    }

    return content;
}

std::vector<unsigned char> PathSystem::GetBinaryContents(const std::string& path) const
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file)
        throw std::runtime_error("File read err: could not open " + path);

    std::streamsize size = file.tellg();
    if (size < 0)
        throw std::runtime_error("File read err: could not size " + path);

    std::vector<unsigned char> bytes(static_cast<std::size_t>(size));
    file.seekg(0, std::ios::beg);
    if (size > 0 && !file.read(reinterpret_cast<char*>(bytes.data()), size))
        throw std::runtime_error("File read err: could not read " + path);

    return bytes;
}

ImageData PathSystem::GetImageContent(const std::string& path) const
{
    stbi_set_flip_vertically_on_load(true);

    ImageData img;
    img.data = stbi_load(path.c_str(), &img.width, &img.height, &img.channels, 0);

    if (!img.data)
        throw std::runtime_error("Failed to read image from " + path);

    return img;
}