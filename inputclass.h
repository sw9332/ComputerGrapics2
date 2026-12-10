////////////////////////////////////////////////////////////////////////////////
// Filename: inputclass.h
////////////////////////////////////////////////////////////////////////////////
#ifndef _INPUTCLASS_H_
#define _INPUTCLASS_H_

#include "DxDefine.h"

#pragma comment(lib, "dxguid.lib")

////////////////////////////////////////////////////////////////////////////////
// Class name: InputClass
////////////////////////////////////////////////////////////////////////////////
class InputClass
{
public:
	InputClass();
	InputClass(const InputClass&);
	~InputClass();

	bool Initialize(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight);
	void Shutdown();
	bool Frame();

	bool IsEscapePressed() const;
	bool IsDIKeyDown(unsigned char dikCode) const;
	bool IsKeyDown(unsigned int vkCode) const;

	float GetMouseDeltaX() const;
	float GetMouseDeltaY() const;
	void ResetMouseDelta();

	bool IsLeftMouseDown() const;
	bool IsRightMouseDown() const;

private:
	bool ReadKeyboard();
	bool ReadMouse();
	void ProcessInput();

private:
	IDirectInput8* m_directInput;
	IDirectInputDevice8* m_keyboard;
	IDirectInputDevice8* m_mouse;

	unsigned char m_keyboardState[256];
	DIMOUSESTATE m_mouseState;

	int m_screenWidth;
	int m_screenHeight;
	float m_mouseDeltaX;
	float m_mouseDeltaY;
};

#endif
