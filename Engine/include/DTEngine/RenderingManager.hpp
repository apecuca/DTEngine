#ifndef DTENGINE_RENDERINGMANAGER_H
#define DTENGINE_RENDERINGMANAGER_H

//
// This class serves as a communication interface 
// with the internal rendering system
// 

#include <string>

namespace DTEngine
{

class Shader;
class Sprite;

class RenderingManager final
{

public:
    static Shader& GetShader(int shaderIndex);
    static int LoadShader(const std::string& vertexFile, const std::string& fragmentFile);
    
    static Sprite& GetSprite(int spriteIndex);
    static int LoadSprite(const std::string& file, float pixelsPerUnit);

    // Loads a TrueType font (.ttf, from the assets folder) for the GUI,
    // rasterized at sizePx pixels tall. Returns its index, for GUIStyle::font.
    // Index 0 is the engine's default font
    static int LoadFont(const std::string& file, float sizePx);

private:
    ~RenderingManager() = default;
    RenderingManager() = default;

};

}

#endif