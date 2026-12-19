#include "system/InputSystem.hpp"

#include <DTEngine/Window.hpp>
#include <DTEngine/Utils.hpp>
#include "system/SystemRegistry.hpp"
#include "utils/InputUtils.hpp"

#include <iostream>

#define GLFW_EXPOSE_NATIVE_WIN32
#include "GLFW/glfw3.h"
#include "GLFW/glfw3native.h"

using namespace DTEngine;

InputSystem* InputSystem::instance = nullptr;

InputSystem::~InputSystem()
{
    if (m_hwnd && m_prevWndProc)
        SetWindowLongPtr(m_hwnd, GWLP_WNDPROC, (LONG_PTR)m_prevWndProc);

    if (m_hwnd) {
        RAWINPUTDEVICE rid[2];
        rid[0] = { 0x01, 0x06, RIDEV_REMOVE, nullptr };
        rid[1] = { 0x01, 0x02, RIDEV_REMOVE, nullptr };
        RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE));
    }

    instance = nullptr;
}

InputSystem::InputSystem() :
	mouseX(0.0f), 
	mouseY(0.0f), 
	unfocusedInput(true)
{
	//
}

bool InputSystem::Init()
{
    GLFWwindow* win = Window::GetInstance()->winPtr;

    m_hwnd = glfwGetWin32Window(win);
    instance = this;

    RAWINPUTDEVICE rid[2];
    rid[0] = { 0x01, 0x06, RIDEV_INPUTSINK, m_hwnd }; // Keyboard
    rid[1] = { 0x01, 0x02, RIDEV_INPUTSINK, m_hwnd }; // Mouse

    if (!RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE)))
        return false;

    m_prevWndProc = (WNDPROC)SetWindowLongPtr(m_hwnd, GWLP_WNDPROC, (LONG_PTR)WndProcHook);

    return true;
}

LRESULT CALLBACK InputSystem::WndProcHook(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_INPUT && instance) {
        instance->OnRawInput((HRAWINPUT)lParam);
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return CallWindowProc(instance->m_prevWndProc, hwnd, msg, wParam, lParam);
}

void InputSystem::OnRawInput(HRAWINPUT handle)
{
    UINT size = 0;
    GetRawInputData(handle, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
    if (size == 0) return;

    std::vector<BYTE> buf(size);
    if (GetRawInputData(handle, RID_INPUT, buf.data(), &size, sizeof(RAWINPUTHEADER)) != size)
        return;

    const RAWINPUT* raw = reinterpret_cast<const RAWINPUT*>(buf.data());

    if (raw->header.dwType == RIM_TYPEKEYBOARD)
    {
        USHORT vkey     = raw->data.keyboard.VKey;
        USHORT scanCode = raw->data.keyboard.MakeCode;
        USHORT flags    = raw->data.keyboard.Flags;
        bool   isE0     = (flags & RI_KEY_E0) != 0;

        switch (vkey)
        {
            case VK_SHIFT:
                vkey = (USHORT)MapVirtualKey(scanCode, MAPVK_VSC_TO_VK_EX);
                break;
            case VK_CONTROL:
                vkey = isE0 ? VK_RCONTROL : VK_LCONTROL;
                break;
            case VK_MENU:
                vkey = isE0 ? VK_RMENU : VK_LMENU;
                break;
        }

        if (vkey == 0 || vkey >= keyboardKeysQnty) return;

        bool isDown = !(flags & RI_KEY_BREAK);
        RegisterKeyboardEvent(KeyboardEvent(vkey, isDown));
    }
    else if (raw->header.dwType == RIM_TYPEMOUSE)
    {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(m_hwnd, &pt);
        mouseX = static_cast<float>(pt.x);
        mouseY = static_cast<float>(pt.y);

        const USHORT bf = raw->data.mouse.usButtonFlags;
        constexpr USHORT downFlags[3] = { RI_MOUSE_BUTTON_1_DOWN, RI_MOUSE_BUTTON_2_DOWN, RI_MOUSE_BUTTON_3_DOWN };
        constexpr USHORT upFlags[3]   = { RI_MOUSE_BUTTON_1_UP,   RI_MOUSE_BUTTON_2_UP,   RI_MOUSE_BUTTON_3_UP   };


        if ((bf & RI_MOUSE_WHEEL) && (unfocusedInput || Window::GetInstance()->solid))
            wheelDelta += static_cast<float>(static_cast<short>(raw->data.mouse.usButtonData)) / WHEEL_DELTA;

        for (int i = 0; i < (int)mButtonsQnty; i++)
        {
            if (bf & downFlags[i]) RegisterMouseButtonEvent(MouseButtonEvent(i, true));
            if (bf & upFlags[i])   RegisterMouseButtonEvent(MouseButtonEvent(i, false));
        }
    }
}

void InputSystem::RegisterKeyboardEvent(const KeyboardEvent& e)
{
    if (!unfocusedInput && !Window::GetInstance()->solid)
        return;

    keyboardQueue.push_back(e);
}

void InputSystem::RegisterMouseButtonEvent(const MouseButtonEvent& e)
{
    if (!unfocusedInput && !Window::GetInstance()->solid)
        return;

    mouseButtonQueue.push_back(e);
}

void InputSystem::ReadInputs()
{
    for (size_t i = 0; i < keyboardQueue.size(); i++) {
        auto e = keyboardQueue.at(i); 

        if (e.key == VK_RCONTROL) {
            if (i + 1 < keyboardQueue.size() && keyboardQueue.at(i + 1).key == VK_RMENU)
                continue;
        }

        if (e.pressed && !keysHeld[e.key]) keysPressedThisFrame[e.key] = true;
        if (!e.pressed && keysHeld[e.key]) keysReleasedThisFrame[e.key] = true;
        keysHeld[e.key] = e.pressed;
    }

    keyboardQueue.clear();

    for (const auto& e : mouseButtonQueue)
    {
        if (e.pressed  && !mButtonsHeld[e.button]) mButtonsPressedThisFrame[e.button]  = true;
        if (!e.pressed &&  mButtonsHeld[e.button]) mButtonsReleasedThisFrame[e.button] = true;
        mButtonsHeld[e.button] = e.pressed;
    }

    mouseButtonQueue.clear();
}

void InputSystem::ResetInputBuffers()
{
	for (int i = 0; i < keyboardKeysQnty; i++) {
		keysPressedThisFrame[i] = false;
		keysHeld[i] = false;
		keysReleasedThisFrame[i] = false;
	}

	for (int i = 0; i < mButtonsQnty; i++) {
		mButtonsPressedThisFrame[i] = false;
		mButtonsHeld[i] = false;
		mButtonsReleasedThisFrame[i] = false;
	}
}

void InputSystem::OnEndOfFrame()
{
    for (int i = 0; i < (int)keyboardKeysQnty; i++) {
        keysPressedThisFrame[i]  = false;
        keysReleasedThisFrame[i] = false;
    }
    for (int i = 0; i < (int)mButtonsQnty; i++) {
        mButtonsPressedThisFrame[i]  = false;
        mButtonsReleasedThisFrame[i] = false;
    }
    wheelDelta = 0.0f;
}

//
// GETTERS AND SETTERS
//

//
// Misc
//

void InputSystem::SetUnfocusedInput(bool value)
{
    unfocusedInput = value;
    ResetInputBuffers();
}

bool InputSystem::GetUnfocusedInput() const
{
    return unfocusedInput;
}

//
// Mouse
//

Vector2 InputSystem::GetMousePosition() const
{
	return Vector2(mouseX, mouseY);
}

float InputSystem::GetMouseWheel() const
{
    return wheelDelta;
}

bool InputSystem::GetMouseButtonDown(int button) const
{
	return mButtonsPressedThisFrame[button];
}

bool InputSystem::GetMouseButton(int button) const
{
	return mButtonsHeld[button];
}

bool InputSystem::GetMouseButtonUp(int button) const
{
	return mButtonsReleasedThisFrame[button];	
}

//
// KEYBOARD
//

bool InputSystem::GetKeyDown(int key) const
{
	return keysPressedThisFrame[key];
}

bool InputSystem::GetKey(int key) const
{
	return keysHeld[key];
}

bool InputSystem::GetKeyUp(int key) const
{
	return keysReleasedThisFrame[key];
}

std::vector<int> InputSystem::GetInput() const
{
	std::vector<int> input = {};

	// Mouse buttons first: their indices are the DTK_MOUSEL/R/M codes
	// (0, 1, 2). No clash with the keyboard below: vkey 0 is dropped in
	// OnRawInput, and 1/2 (VK_LBUTTON/VK_RBUTTON) never come from it
	for (int i = 0; i < (int)mButtonsQnty; i++) {
		if (mButtonsPressedThisFrame[i] || mButtonsHeld[i])
			input.push_back(i);
	}

	for (int i = 0; i < (int)keyboardKeysQnty; i++) {
		if (keysPressedThisFrame[i] || keysHeld[i])
			input.push_back(i);
	}

	return input;
}