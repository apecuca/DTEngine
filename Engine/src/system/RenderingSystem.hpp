#ifndef INCLUDED_RENDERINGSYSTEM_H
#define INCLUDED_RENDERINGSYSTEM_H

#include "system/InternalSystem.hpp"

#include <DTEngine/Utils.hpp>
#include <iostream>
#include <memory>
#include <vector>

namespace DTEngine {

class Window;
class Shader;
class Sprite;
class SpriteRenderer;
class Font;

class RenderingSystem : public InternalSystem
{
friend class SystemRegistry;
friend class RenderingManager;
friend class Engine;

public:
    virtual ~RenderingSystem();
    RenderingSystem();
    
    // Returns if the main window is still running
    bool IsWindowRunning() const;

    // Size of the main window in pixels ({0, 0} if there's no window)
    Vector2 GetWindowSize() const;

    void AddRenderSource(SpriteRenderer* spr);
    void RemoveRenderSource(SpriteRenderer* spr);

    Shader& GetShader(int shaderIndex);
    int LoadShader(const std::string& vertexFile, const std::string& fragmentFile);
    void LoadInternalShader(const std::string& vertexFile, const std::string& fragmentFile, std::unique_ptr<Shader>& out);
    void LoadInternalShader(const std::string& vertexFile, const std::string& fragmentFile);
    
    Sprite& GetSprite(int spriteIndex);
    bool IsValidSpriteIndex(int spriteIndex) const;
    int LoadSprite(const std::string& file, float pixelsPerUnit);
    void LoadInternalSprite(const std::string& file, float pixelsPerUnit);

    // GUI fonts, rasterized at sizePx. Index 0 is the engine's default font
    Font& GetFont(int fontIndex);
    bool IsValidFontIndex(int fontIndex) const;
    int LoadFont(const std::string& file, float sizePx);
    void LoadInternalFont(const std::string& file, float sizePx);

    void SetAnimationFramerate(int framerate);
    int GetAnimationFramerate() const;
    float GetFramesInTimeInterval(float time) const;
    
    bool IsPositionSolid(int x, int y, Vector2 size) const;

    // Reallocates the world and solid framebuffer textures at the window's
    // new size (from Window's framebuffer size callback). Does nothing before
    // they exist
    void ResizeFramebuffers(int width, int height);

    // A main camera exists, is enabled and its GameObject is active. Without
    // one, the frame is a black screen with a message and no GUI
    bool HasActiveCamera() const;

protected:
    bool Init() override;
    
private:
    bool InitAndConfigWindow();
    bool ConfigPostProcessing();
    void RenderCycle();

    enum RenderPassType { WORLD, SOLID };
    void RenderPass(unsigned int& frameBufferObject, const RenderPassType renderType,
                    const Matrix3& viewMat, const Matrix3& projMat);
    void ClearPass(unsigned int& frameBufferObject, float r, float g, float b, float a);

private:
    std::unique_ptr<DTEngine::Window> window;

    std::vector<std::unique_ptr<Shader>> loadedShaders;
    std::vector<std::unique_ptr<Sprite>> loadedSprites;
    std::vector<std::unique_ptr<Font>> loadedFonts;

    std::vector<SpriteRenderer*> renderers;

    int animationFramerate = 24;

    // Frame Buffer Object, Frame Buffer Texture, Render Buffer Object
    unsigned int worldFBO = 0, worldFBT = 0;
    unsigned int solidFBO = 0, solidFBT = 0;
    std::unique_ptr<Shader> solidPassShader;
    unsigned int screenquadVAO, screenquadVBO;
    std::unique_ptr<Shader> screenShader;
};
}

#endif