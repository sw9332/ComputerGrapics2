////////////////////////////////////////////////////////////////////////////////
// Filename: inputclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "inputclass.h"
#include <cstring>

InputClass::InputClass()
{
	m_directInput = nullptr;
	m_keyboard = nullptr;
	m_mouse = nullptr;

	memset(m_keyboardState, 0, sizeof(m_keyboardState));
	memset(&m_mouseState, 0, sizeof(m_mouseState));

	m_screenWidth = 0;
	m_screenHeight = 0;
	m_mouseDeltaX = 0.0f;
	m_mouseDeltaY = 0.0f;
}

InputClass::InputClass(const InputClass& other)
{
}

InputClass::~InputClass()
{
}

bool InputClass::Initialize(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight)
{
	HRESULT result;

	m_screenWidth = screenWidth;
	m_screenHeight = screenHeight;
	m_mouseDeltaX = 0.0f;
	m_mouseDeltaY = 0.0f;
	memset(m_keyboardState, 0, sizeof(m_keyboardState));
	memset(&m_mouseState, 0, sizeof(m_mouseState));

	// Initialize the main DirectInput interface.
	result = DirectInput8Create(hinstance, DIRECTINPUT_VERSION, IID_IDirectInput8, (void**)&m_directInput, NULL);
	if (FAILED(result))
	{
		return false;
	}

	// Initialize the DirectInput interface for the keyboard.
	result = m_directInput->CreateDevice(GUID_SysKeyboard, &m_keyboard, NULL);
	if (FAILED(result))
	{
		return false;
	}

	result = m_keyboard->SetDataFormat(&c_dfDIKeyboard);
	if (FAILED(result))
	{
		return false;
	}

	result = m_keyboard->SetCooperativeLevel(hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	if (FAILED(result))
	{
		return false;
	}

	m_keyboard->Acquire();

	// Initialize the DirectInput interface for the mouse.
	result = m_directInput->CreateDevice(GUID_SysMouse, &m_mouse, NULL);
	if (FAILED(result))
	{
		return false;
	}

	result = m_mouse->SetDataFormat(&c_dfDIMouse);
	if (FAILED(result))
	{
		return false;
	}

	result = m_mouse->SetCooperativeLevel(hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	if (FAILED(result))
	{
		return false;
	}

	m_mouse->Acquire();

	return true;
}

void InputClass::Shutdown()
{
	if (m_mouse)
	{
		m_mouse->Unacquire();
		m_mouse->Release();
		m_mouse = nullptr;
	}

	if (m_keyboard)
	{
		m_keyboard->Unacquire();
		m_keyboard->Release();
		m_keyboard = nullptr;
	}

	if (m_directInput)
	{
		m_directInput->Release();
		m_directInput = nullptr;
	}
}

bool InputClass::Frame()
{
	if (!ReadKeyboard())
	{
		return false;
	}

	if (!ReadMouse())
	{
		return false;
	}

	ProcessInput();

	return true;
}

bool InputClass::ReadKeyboard()
{
	if (!m_keyboard)
		return false;

	HRESULT result = m_keyboard->GetDeviceState(sizeof(m_keyboardState), (LPVOID)&m_keyboardState);
	if (FAILED(result))
	{
		if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED)
		{
			if (FAILED(m_keyboard->Acquire()))
			{
				memset(m_keyboardState, 0, sizeof(m_keyboardState));
			}
		}
		else
		{
			memset(m_keyboardState, 0, sizeof(m_keyboardState));
		}
	}

	return true;
}

bool InputClass::ReadMouse()
{
	if (!m_mouse)
		return false;

	HRESULT result = m_mouse->GetDeviceState(sizeof(DIMOUSESTATE), (LPVOID)&m_mouseState);
	if (FAILED(result))
	{
		if (result == DIERR_INPUTLOST || result == DIERR_NOTACQUIRED)
		{
			if (FAILED(m_mouse->Acquire()))
			{
				memset(&m_mouseState, 0, sizeof(m_mouseState));
			}
		}
		else
		{
			memset(&m_mouseState, 0, sizeof(m_mouseState));
		}
	}

	return true;
}

void InputClass::ProcessInput()
{
	m_mouseDeltaX = static_cast<float>(m_mouseState.lX);
	m_mouseDeltaY = static_cast<float>(m_mouseState.lY);
}

bool InputClass::IsEscapePressed() const
{
	return (m_keyboardState[DIK_ESCAPE] & 0x80) != 0;
}

bool InputClass::IsDIKeyDown(unsigned char dikCode) const
{
	return (m_keyboardState[dikCode] & 0x80) != 0;
}

bool InputClass::IsKeyDown(unsigned int vkCode) const
{
	switch (vkCode)
	{
	case VK_ESCAPE:  return IsDIKeyDown(DIK_ESCAPE);
	case VK_SPACE:   return IsDIKeyDown(DIK_SPACE);
	case VK_SHIFT:   return IsDIKeyDown(DIK_LSHIFT) || IsDIKeyDown(DIK_RSHIFT);
	case VK_CONTROL: return IsDIKeyDown(DIK_LCONTROL) || IsDIKeyDown(DIK_RCONTROL);
	case VK_UP:      return IsDIKeyDown(DIK_UP);
	case VK_DOWN:    return IsDIKeyDown(DIK_DOWN);
	case VK_LEFT:    return IsDIKeyDown(DIK_LEFT);
	case VK_RIGHT:   return IsDIKeyDown(DIK_RIGHT);
	case 'W':        return IsDIKeyDown(DIK_W);
	case 'A':        return IsDIKeyDown(DIK_A);
	case 'S':        return IsDIKeyDown(DIK_S);
	case 'D':        return IsDIKeyDown(DIK_D);
	case 'Q':        return IsDIKeyDown(DIK_Q);
	case 'E':        return IsDIKeyDown(DIK_E);
	case 'C':        return IsDIKeyDown(DIK_C);
	case 'R':        return IsDIKeyDown(DIK_R);
	case '5':        return IsDIKeyDown(DIK_5);
	case '6':        return IsDIKeyDown(DIK_6);
	case '7':        return IsDIKeyDown(DIK_7);
	case '8':        return IsDIKeyDown(DIK_8);
	case '9':        return IsDIKeyDown(DIK_9);
	default:         return false;
	}
}

float InputClass::GetMouseDeltaX() const
{
	return m_mouseDeltaX;
}

float InputClass::GetMouseDeltaY() const
{
	return m_mouseDeltaY;
}

void InputClass::ResetMouseDelta()
{
	m_mouseDeltaX = 0.0f;
	m_mouseDeltaY = 0.0f;
}

bool InputClass::IsLeftMouseDown() const
{
	return (m_mouseState.rgbButtons[0] & 0x80) != 0;
}

bool InputClass::IsRightMouseDown() const
{
	return (m_mouseState.rgbButtons[1] & 0x80) != 0;
}
