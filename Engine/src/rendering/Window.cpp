#include "Window.hpp"

#include <DTEngine/Utils.hpp>
#include "system/SystemRegistry.hpp"
#include "system/RenderingSystem.hpp"
#include "system/InputSystem.hpp"

#include "glad/glad.h"
#include <stdexcept>
#include "GLFW/glfw3.h"

DTEngine::Window* DTEngine::Window::instance;

using namespace DTEngine;

Window::~Window()
{
    instance = nullptr;
}

Window::Window(int _width, int _height, std::string _name)
:
width(_width), height(_height), overridingState(false)
{
    if (instance != nullptr)
        throw std::runtime_error("Duplicated window instance");
    
    instance = this;

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    // Same size as the screen results in black background
    width = mode->width + 1;
    height = mode->height + 1;

    winPtr = glfwCreateWindow(width, height, _name.c_str(), NULL, NULL);

    if (!winPtr) {
        glfwTerminate();
        throw std::runtime_error("Failed to initialize Window");
    }

    int xpos, ypos;
    glfwGetMonitorPos(monitor, &xpos, &ypos);
    glfwSetWindowPos(winPtr, xpos, ypos);
}

void Window::ConfigWindow()
{
    // Set viewport size
	glViewport(0, 0, width, height);

    // Set callbacks
	glfwSetFramebufferSizeCallback(winPtr, callback_framebufferSize);
}

void Window::Clear(float r, float g, float b, float a)
{
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Window::SwapBuffers()
{
    glfwSwapBuffers(winPtr);
}

void Window::ReadInputs()
{
    glfwPollEvents();

    UpdateSolidState();
}

void Window::UpdateSolidState()
{
    if (overridingState)
        return;

    Vector2 mousePos = SystemRegistry::GetSystem<InputSystem>()->GetMousePosition();
    bool newSolid = SystemRegistry::GetSystem<RenderingSystem>()->IsPositionSolid(mousePos.x, mousePos.y, GetSize());
    if (newSolid != solid)
        SetSolidState(newSolid, false);
}

void Window::SetSolidState(bool state, bool overrideInternalLogic)
{
    solid = state;
    overridingState = overrideInternalLogic;
    glfwSetWindowAttrib(winPtr, GLFW_MOUSE_PASSTHROUGH, !solid);
}

bool Window::IsRunning() const
{
    return !glfwWindowShouldClose(winPtr);
}

void Window::callback_framebufferSize(GLFWwindow* window, int newWidth, int newHeight)
{
    // Already the real framebuffer size: the + 1 of the creation (see the
    // constructor) is part of it. Adding it again made GetSize() 1 px larger
    // than the framebuffer, and IsPositionSolid read 1 px off in Y
	instance->width = newWidth;
	instance->height = newHeight;

	glViewport(0, 0, instance->width, instance->height);

    // The world and solid framebuffers follow the window, so the world is
    // drawn at the new size and clicks still land on what's drawn. Skipped
    // while minimized (0 x 0): they keep the last size until it comes back
    RenderingSystem* rendering = SystemRegistry::GetSystem<RenderingSystem>();
    if (rendering != nullptr && newWidth > 0 && newHeight > 0)
        rendering->ResizeFramebuffers(newWidth, newHeight);
}

Vector2 Window::GetSize() const
{
    return Vector2(width, height);
}