// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <cwchar>

inline uint32_t findProcessId(const wchar_t* name)
{
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    uint32_t pid = 0;

    if (Process32FirstW(snapshot, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, name) == 0) {
                pid = entry.th32ProcessID;
                break;
            }
        } while (Process32NextW(snapshot, &entry));
    }

    CloseHandle(snapshot);
    return pid;
}

struct WindowSearch {
    uint32_t pid;
    HWND window;
};

inline BOOL CALLBACK windowSearchProc(HWND window, LPARAM param)
{
    WindowSearch* search = reinterpret_cast<WindowSearch*>(param);

    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid != search->pid) return TRUE;
    if (!IsWindowVisible(window)) return TRUE;
    if (GetWindow(window, GW_OWNER)) return TRUE;

    search->window = window;
    return FALSE;
}

inline HWND findWindowByPid(uint32_t pid)
{
    WindowSearch search{ pid, nullptr };
    EnumWindows(windowSearchProc, reinterpret_cast<LPARAM>(&search));
    return search.window;
}
