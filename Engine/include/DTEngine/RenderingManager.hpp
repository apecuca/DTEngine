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

    // Loads a TrueType font (.ttf, from the assets folder) for the GUI.
    // Returns its index, for GUIStyle::font. Index 0 is the engine's default font.
    // The font draws at any size (GUIStyle::fontSize); sizePx is only its
    // default, used by styles that leave fontSize at 0
    static int LoadFont(const std::string& file, float sizePx);

    // Same, with the default size of DEFAULT_FONT_SIZE pixels
    static int LoadFont(const std::string& file);

    static constexpr float DEFAULT_FONT_SIZE = 18.0f;

private:
    ~RenderingManager() = default;
    RenderingManager() = default;

};

}

#endif