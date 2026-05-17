// dinput8.cpp - the detoured library

#include "pch.h"

#include <Windows.h>
#include <MinHook.h>
#include <string>

// Forward calls to real dinput8.dll
#pragma comment(linker, "/export:DirectInput8Create=C:\\Windows\\System32\\dinput8.DirectInput8Create")

// ptr to old FindNextFileW
typedef BOOL(WINAPI* FindNextFileW_t)(HANDLE hFindFile, LPWIN32_FIND_DATAW lpFindFileData);

// kernel32
FindNextFileW_t fpFindNextFileW = NULL;

// kernelbase (WoW64)
FindNextFileW_t fpFindNextFileWkb = NULL;

static BOOL CallOriginalFindNextFileW(HANDLE hFindFile, LPWIN32_FIND_DATAW lpFindFileData) {
	// prefer kernelbase if available, then try kernel32
	if (fpFindNextFileWkb) return fpFindNextFileWkb(hFindFile, lpFindFileData);
	if (fpFindNextFileW) return fpFindNextFileW(hFindFile, lpFindFileData);
	SetLastError(ERROR_INVALID_FUNCTION);
	return FALSE;
}

BOOL WINAPI DetourFindNextFileW(HANDLE hFindFile, LPWIN32_FIND_DATAW lpFindFileData) {
	// call original function to get result
	BOOL result = CallOriginalFindNextFileW(hFindFile, lpFindFileData);

	// found something
	if (result && _wcsicmp(lpFindFileData->cFileName, L"steam_autocloud.vdf") == 0) {
		// skip this file, call function again
		return DetourFindNextFileW(hFindFile, lpFindFileData);
	}

	return result;
}

// dll entry point
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
	switch (ul_reason_for_call) {
		case DLL_PROCESS_ATTACH:
			// disable DLL_THREAD_ATTACH, DLL_THREAD_DETACH so we don't run on every thread
			DisableThreadLibraryCalls(hModule);

			if (MH_Initialize() == MH_OK) {
				// WoW64 has FindNextFileW in kernelbase.dll
				MH_CreateHookApi(
					// DLL
					L"kernelbase",
					// Function
					"FindNextFileW",
					// Ptr to replacement function
					&DetourFindNextFileW,
					// creates callable pointer to original FindNextFileW
					reinterpret_cast<LPVOID*>(&fpFindNextFileWkb)
				);

				// 32bit has FindNextFileW in kernel32.dll
				MH_CreateHookApi(
					// DLL
					L"kernel32",
					// Function
					"FindNextFileW",
					// Ptr to replacement function
					&DetourFindNextFileW,
					// creates callable pointer to original FindNextFileW
					reinterpret_cast<LPVOID*>(&fpFindNextFileW)
				);

				MH_EnableHook(MH_ALL_HOOKS);
			}

			break;
		case DLL_PROCESS_DETACH:
			MH_Uninitialize();
			break;
	}

	return TRUE;
}