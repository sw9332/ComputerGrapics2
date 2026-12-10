////////////////////////////////////////////////////////////////////////////////
// Filename: systemclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include "systemclass.h"
#include <vector>
#include <cstring>

#pragma comment(lib, "dsound.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")


SystemClass::SystemClass()
{
	m_Input = 0;
	m_Graphics = 0;

	m_mouseCaptured = false;
	m_mouseCenter = { 0, 0 };
	m_hFontMemResource = nullptr;
	m_directSound = nullptr;
	m_primaryBuffer = nullptr;
	m_bgmBuffer = nullptr;
}
SystemClass::SystemClass(const SystemClass& other) {}
SystemClass::~SystemClass() {}


bool SystemClass::Initialize()
{
	int screenWidth, screenHeight;
	bool result;

	// Load user-provided Cafe24PROSlimMax.otf into process memory
	m_hFontMemResource = nullptr;
	const wchar_t* fontCandidates[] = {
		L"./data/Font/Cafe24PROSlimMax.otf",
		L"data/Font/Cafe24PROSlimMax.otf",
		L"Framework/data/Font/Cafe24PROSlimMax.otf",
		L"../data/Font/Cafe24PROSlimMax.otf"
	};
	for (const wchar_t* fontPath : fontCandidates)
	{
		FILE* fp = nullptr;
		_wfopen_s(&fp, fontPath, L"rb");
		if (fp)
		{
			fseek(fp, 0, SEEK_END);
			long sz = ftell(fp);
			fseek(fp, 0, SEEK_SET);
			if (sz > 0)
			{
				std::vector<BYTE> fontBuf(sz);
				fread(fontBuf.data(), 1, sz, fp);
				DWORD numFonts = 0;
				m_hFontMemResource = AddFontMemResourceEx(fontBuf.data(), (DWORD)fontBuf.size(), NULL, &numFonts);
			}
			fclose(fp);
			if (m_hFontMemResource)
				break;
		}
	}

	screenWidth = 0;
	screenHeight = 0;

	InitializeWindows(screenWidth, screenHeight);

	m_Input = new InputClass;
	if(!m_Input)
	{
		return false;
	}

	result = m_Input->Initialize(m_hinstance, m_hwnd, screenWidth, screenHeight);
	if(!result)
	{
		MessageBox(m_hwnd, L"Could not initialize the input object.", L"Error", MB_OK);
		return false;
	}

	m_Graphics = new GraphicsClass;
	if(!m_Graphics)
	{
		return false;
	}

	result = m_Graphics->Initialize(screenWidth, screenHeight, m_hwnd);
	if(!result)
	{
		return false;
	}

	const wchar_t* bgmCandidates[] = {
		L"./data/Sound/BGM.mp3",
		L"data/Sound/BGM.mp3",
		L"Framework/data/Sound/BGM.mp3",
		L"../data/Sound/BGM.mp3"
	};
	for (const wchar_t* bgmPath : bgmCandidates)
	{
		if (GetFileAttributesW(bgmPath) != INVALID_FILE_ATTRIBUTES)
		{
			InitializeDirectSound(m_hwnd, bgmPath);
			break;
		}
	}
	
	return true;
}


void SystemClass::Shutdown()
{
	ShutdownDirectSound();

	if(m_Graphics)
	{
		m_Graphics->Shutdown();
		delete m_Graphics;
		m_Graphics = 0;
	}

	ShutdownWindows();

	if(m_Input)
	{
		m_Input->Shutdown();
		delete m_Input;
		m_Input = 0;
	}

	if (m_hFontMemResource)
	{
		RemoveFontMemResourceEx(m_hFontMemResource);
		m_hFontMemResource = nullptr;
	}
	
	return;
}


void SystemClass::Run()
{
	MSG msg;
	bool done, result;

	ZeroMemory(&msg, sizeof(MSG));

	done = false;
	while(!done)
	{
		if(PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		if(msg.message == WM_QUIT)
		{
			done = true;
		}
		else
		{
			result = Frame();
			if(!result)
			{
				done = true;
			}
		}

	}

	return;
}


bool SystemClass::Frame()
{
	if (!m_Input->Frame())
		return false;

	if (m_Input->IsEscapePressed())
		return false;

	if (GetForegroundWindow() == m_hwnd)
	{
		RECT rect;
		GetClientRect(m_hwnd, &rect);
		POINT topLeft = { rect.left, rect.top };
		POINT bottomRight = { rect.right, rect.bottom };
		ClientToScreen(m_hwnd, &topLeft);
		ClientToScreen(m_hwnd, &bottomRight);
		RECT clipRect = { topLeft.x, topLeft.y, bottomRight.x, bottomRight.y };
		ClipCursor(&clipRect);
	}
	else
	{
		ClipCursor(NULL);
		m_Input->ResetMouseDelta();
	}

	bool result = m_Graphics->Frame(m_Input);

	m_Input->ResetMouseDelta();

	return result;
}

void SystemClass::ChangeResolution(int width, int height, bool fullscreen)
{
	if (fullscreen)
	{
		SetWindowLongPtr(m_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
		SetWindowPos(m_hwnd, HWND_TOP, 0, 0, width, height, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
	}
	else
	{
		RECT rc = { 0, 0, width, height };
		AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
		int winW = rc.right - rc.left;
		int winH = rc.bottom - rc.top;
		int posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
		int posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;
		if (posX < 0) posX = 0;
		if (posY < 0) posY = 0;
		SetWindowLongPtr(m_hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
		SetWindowPos(m_hwnd, HWND_TOP, posX, posY, winW, winH, SWP_SHOWWINDOW | SWP_FRAMECHANGED);
	}

	if (m_Graphics)
	{
		m_Graphics->OnResize(width, height, fullscreen, m_hwnd);
	}
}


LRESULT CALLBACK SystemClass::MessageHandler(HWND hwnd, UINT umsg, WPARAM wparam, LPARAM lparam)
{
	if (!m_Input)
		return DefWindowProc(hwnd, umsg, wparam, lparam);

	switch(umsg)
	{
		default: return DefWindowProc(hwnd, umsg, wparam, lparam);
	}
}

void SystemClass::InitializeWindows(int& screenWidth, int& screenHeight)
{
	WNDCLASSEX wc;
	DEVMODE dmScreenSettings;
	int posX, posY;

	ApplicationHandle = this;
	m_hinstance = GetModuleHandle(NULL);

	m_applicationName = L"A Peaceful Haven: The Village Square";

	wc.style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc   = WndProc;
	wc.cbClsExtra    = 0;
	wc.cbWndExtra    = 0;
	wc.hInstance     = m_hinstance;
	wc.hIcon		 = LoadIcon(NULL, IDI_WINLOGO);
	wc.hIconSm       = wc.hIcon;
	wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName  = NULL;
	wc.lpszClassName = m_applicationName;
	wc.cbSize        = sizeof(WNDCLASSEX);

	RegisterClassEx(&wc);

	screenWidth  = GetSystemMetrics(SM_CXSCREEN);
	screenHeight = GetSystemMetrics(SM_CYSCREEN);

	if (FULL_SCREEN)
	{
		memset(&dmScreenSettings, 0, sizeof(dmScreenSettings));
		dmScreenSettings.dmSize       = sizeof(dmScreenSettings);
		dmScreenSettings.dmPelsWidth  = (unsigned long)screenWidth;
		dmScreenSettings.dmPelsHeight = (unsigned long)screenHeight;
		dmScreenSettings.dmBitsPerPel = 32;			
		dmScreenSettings.dmFields     = DM_BITSPERPEL | DM_PELSWIDTH | DM_PELSHEIGHT;

		ChangeDisplaySettings(&dmScreenSettings, CDS_FULLSCREEN);

		posX = posY = 0;

		m_hwnd = CreateWindowEx(WS_EX_APPWINDOW, m_applicationName, m_applicationName,
			WS_CLIPSIBLINGS | WS_CLIPCHILDREN | WS_POPUP,
			posX, posY, screenWidth, screenHeight, NULL, NULL, m_hinstance, NULL);
	}
	else
	{
		DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
		RECT workArea = {};
		SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0);
		int maxClientW = (workArea.right - workArea.left) - 40;
		int maxClientH = (workArea.bottom - workArea.top) - 60;

		screenWidth  = (1600 < maxClientW) ? 1600 : maxClientW;
		screenHeight = (900 < maxClientH) ? 900 : maxClientH;

		RECT rc = { 0, 0, screenWidth, screenHeight };
		AdjustWindowRectEx(&rc, style, FALSE, WS_EX_APPWINDOW);
		int winW = rc.right - rc.left;
		int winH = rc.bottom - rc.top;

		posX = workArea.left + ((workArea.right - workArea.left) - winW) / 2;
		posY = workArea.top + ((workArea.bottom - workArea.top) - winH) / 2;

		m_hwnd = CreateWindowEx(WS_EX_APPWINDOW, m_applicationName, m_applicationName,
			style, posX, posY, winW, winH, NULL, NULL, m_hinstance, NULL);

		RECT clientRc = {};
		GetClientRect(m_hwnd, &clientRc);
		screenWidth = clientRc.right - clientRc.left;
		screenHeight = clientRc.bottom - clientRc.top;
	}

	ShowWindow(m_hwnd, SW_SHOW);
	SetForegroundWindow(m_hwnd);
	SetFocus(m_hwnd);

	ShowCursor(false);

	return;
}


void SystemClass::ShutdownWindows()
{
	ClipCursor(NULL);
	ShowCursor(true);

	if (FULL_SCREEN) ChangeDisplaySettings(NULL, 0);

	DestroyWindow(m_hwnd);
	m_hwnd = NULL;

	UnregisterClass(m_applicationName, m_hinstance);
	m_hinstance = NULL;
	ApplicationHandle = NULL;

	return;
}


bool SystemClass::InitializeDirectSound(HWND hwnd, const wchar_t* audioPath)
{
	if (FAILED(DirectSoundCreate8(NULL, &m_directSound, NULL)))
		return false;

	if (FAILED(m_directSound->SetCooperativeLevel(hwnd, DSSCL_PRIORITY)))
		return false;

	DSBUFFERDESC primaryDesc = {};
	primaryDesc.dwSize = sizeof(DSBUFFERDESC);
	primaryDesc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME;
	if (FAILED(m_directSound->CreateSoundBuffer(&primaryDesc, &m_primaryBuffer, NULL)))
		return false;

	WAVEFORMATEX primaryFmt = {};
	primaryFmt.wFormatTag = WAVE_FORMAT_PCM;
	primaryFmt.nSamplesPerSec = 44100;
	primaryFmt.wBitsPerSample = 16;
	primaryFmt.nChannels = 2;
	primaryFmt.nBlockAlign = (primaryFmt.wBitsPerSample / 8) * primaryFmt.nChannels;
	primaryFmt.nAvgBytesPerSec = primaryFmt.nSamplesPerSec * primaryFmt.nBlockAlign;
	m_primaryBuffer->SetFormat(&primaryFmt);

	// Decode MP3 (or any audio) into PCM via Windows Media Foundation
	HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	bool shouldUninitCom = (hrCom == S_OK || hrCom == S_FALSE);

	if (FAILED(MFStartup(MF_VERSION)))
	{
		if (shouldUninitCom) CoUninitialize();
		return false;
	}

	IMFSourceReader* reader = nullptr;
	IMFMediaType* partialType = nullptr;
	IMFMediaType* outputType = nullptr;
	WAVEFORMATEX* pcmFmt = nullptr;
	UINT32 pcmFmtSize = 0;
	std::vector<BYTE> pcmData;

	auto cleanupMF = [&]()
	{
		if (pcmFmt) CoTaskMemFree(pcmFmt);
		if (outputType) outputType->Release();
		if (partialType) partialType->Release();
		if (reader) reader->Release();
		MFShutdown();
		if (shouldUninitCom) CoUninitialize();
	};

	if (FAILED(MFCreateSourceReaderFromURL(audioPath, nullptr, &reader)))
	{
		cleanupMF();
		return false;
	}

	if (FAILED(MFCreateMediaType(&partialType)) ||
		FAILED(partialType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio)) ||
		FAILED(partialType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM)) ||
		FAILED(reader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, partialType)))
	{
		cleanupMF();
		return false;
	}

	if (FAILED(reader->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &outputType)) ||
		FAILED(MFCreateWaveFormatExFromMFMediaType(outputType, &pcmFmt, &pcmFmtSize)))
	{
		cleanupMF();
		return false;
	}

	while (true)
	{
		DWORD flags = 0;
		IMFSample* sample = nullptr;
		if (FAILED(reader->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, nullptr, &sample)))
			break;

		if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
		{
			if (sample) sample->Release();
			break;
		}

		if (sample)
		{
			IMFMediaBuffer* buf = nullptr;
			if (SUCCEEDED(sample->ConvertToContiguousBuffer(&buf)))
			{
				BYTE* ptr = nullptr;
				DWORD len = 0;
				if (SUCCEEDED(buf->Lock(&ptr, nullptr, &len)) && len > 0)
				{
					size_t oldSize = pcmData.size();
					pcmData.resize(oldSize + len);
					memcpy(pcmData.data() + oldSize, ptr, len);
					buf->Unlock();
				}
				buf->Release();
			}
			sample->Release();
		}
	}

	if (pcmData.empty())
	{
		cleanupMF();
		return false;
	}

	DSBUFFERDESC secDesc = {};
	secDesc.dwSize = sizeof(DSBUFFERDESC);
	secDesc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_GLOBALFOCUS;
	secDesc.dwBufferBytes = static_cast<DWORD>(pcmData.size());
	secDesc.lpwfxFormat = pcmFmt;

	HRESULT hrBuf = m_directSound->CreateSoundBuffer(&secDesc, &m_bgmBuffer, NULL);
	cleanupMF();

	if (FAILED(hrBuf) || !m_bgmBuffer)
		return false;

	void* pAudio1 = nullptr;
	void* pAudio2 = nullptr;
	DWORD bytes1 = 0, bytes2 = 0;
	if (FAILED(m_bgmBuffer->Lock(0, static_cast<DWORD>(pcmData.size()), &pAudio1, &bytes1, &pAudio2, &bytes2, 0)))
		return false;

	memcpy(pAudio1, pcmData.data(), bytes1);
	if (pAudio2 && bytes2 > 0)
		memcpy(pAudio2, pcmData.data() + bytes1, bytes2);

	m_bgmBuffer->Unlock(pAudio1, bytes1, pAudio2, bytes2);

	m_bgmBuffer->SetCurrentPosition(0);
	m_bgmBuffer->Play(0, 0, DSBPLAY_LOOPING);

	return true;
}


void SystemClass::ShutdownDirectSound()
{
	if (m_bgmBuffer)
	{
		m_bgmBuffer->Stop();
		m_bgmBuffer->Release();
		m_bgmBuffer = nullptr;
	}

	if (m_primaryBuffer)
	{
		m_primaryBuffer->Release();
		m_primaryBuffer = nullptr;
	}

	if (m_directSound)
	{
		m_directSound->Release();
		m_directSound = nullptr;
	}
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT umessage, WPARAM wparam, LPARAM lparam)
{
	switch(umessage)
	{
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		case WM_CLOSE:
			PostQuitMessage(0);		
			return 0;
		default: return ApplicationHandle ? ApplicationHandle->MessageHandler(hwnd, umessage, wparam, lparam) : DefWindowProc(hwnd, umessage, wparam, lparam);
	}
}
