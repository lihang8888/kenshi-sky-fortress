// SPDX-License-Identifier: GPL-3.0-or-later
// Load check only: this plugin does not access or move game entities.
#include <Windows.h>
#include <Debug.h>
#include <cstdio>
#include <cwchar>

namespace
{
    void WriteLoadMarker()
    {
        HMODULE module = NULL;
        if (!GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&WriteLoadMarker), &module))
            return;

        wchar_t path[MAX_PATH];
        const DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return;
        wchar_t* filename = std::wcsrchr(path, L'\\');
        if (!filename)
            return;
        ++filename;
        if (wcscpy_s(filename, MAX_PATH - (filename - path), L"load-check.txt") != 0)
            return;

        SYSTEMTIME now;
        GetSystemTime(&now);
        char message[256];
        const int size = sprintf_s(message, sizeof(message),
            "FloatingBaseProbe loaded successfully.\r\n"
            "Stage 1: plugin loading only.\r\n"
            "UTC: %04u-%02u-%02u %02u:%02u:%02u\r\n",
            now.wYear, now.wMonth, now.wDay,
            now.wHour, now.wMinute, now.wSecond);
        if (size <= 0)
            return;

        HANDLE file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, NULL,
            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (file == INVALID_HANDLE_VALUE)
        {
            ErrorLog("[FloatingBaseProbe] Could not write load-check.txt.");
            return;
        }
        DWORD written = 0;
        if (!WriteFile(file, message, static_cast<DWORD>(size), &written, NULL)
            || written != static_cast<DWORD>(size))
            ErrorLog("[FloatingBaseProbe] Could not finish load-check.txt.");
        CloseHandle(file);
    }
}

// RE_Kenshi's official example exports this C++ entry point.
__declspec(dllexport) void startPlugin()
{
    DebugLog("[FloatingBaseProbe] Plugin loaded. Stage 1: loading only.");
    WriteLoadMarker();
}
