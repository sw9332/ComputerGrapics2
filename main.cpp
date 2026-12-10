////////////////////////////////////////////////////////////////////////////////
// Filename: main.cpp
////////////////////////////////////////////////////////////////////////////////
#include "systemclass.h"
#include <string>

// Auto-detect and set working directory so ./data/ is always reachable
static void EnsureWorkingDirectory()
{
	DWORD attrib = GetFileAttributesW(L"./data");
	if (attrib != INVALID_FILE_ATTRIBUTES && (attrib & FILE_ATTRIBUTE_DIRECTORY))
	{
		return;
	}

	wchar_t exePath[MAX_PATH];
	if (GetModuleFileNameW(NULL, exePath, MAX_PATH) > 0)
	{
		wchar_t* lastSlash = wcsrchr(exePath, L'\\');
		if (!lastSlash) lastSlash = wcsrchr(exePath, L'/');
		if (lastSlash) *lastSlash = L'\0';

		std::wstring candidates[] = {
			std::wstring(exePath),
			std::wstring(exePath) + L"\\..",
			std::wstring(exePath) + L"\\..\\Framework",
			std::wstring(exePath) + L"\\Framework",
			std::wstring(exePath) + L"\\..\\..",
			std::wstring(exePath) + L"\\..\\..\\Framework"
		};

		for (const auto& dir : candidates)
		{
			std::wstring testData = dir + L"\\data";
			attrib = GetFileAttributesW(testData.c_str());
			if (attrib != INVALID_FILE_ATTRIBUTES && (attrib & FILE_ATTRIBUTE_DIRECTORY))
			{
				SetCurrentDirectoryW(dir.c_str());
				return;
			}
		}
	}
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR pScmdline, int iCmdshow)
{
	SetProcessDPIAware();
	EnsureWorkingDirectory();

	SystemClass* System;
	bool result;
	
	
	// Create the system object.
	System = new SystemClass;
	if(!System)
	{
		return 0;
	}

	// Initialize and run the system object.
	result = System->Initialize();
	if(result)
	{
		System->Run();
	}

	// Shutdown and release the system object.
	System->Shutdown();
	delete System;
	System = 0;

	return 0;
}