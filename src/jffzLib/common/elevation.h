#pragma once

#include <windows.h>
#include <wil/resource.h>

inline bool is_token_elevated(HANDLE process)
{
    wil::unique_handle token;
    TOKEN_ELEVATION elevation{};
    DWORD size = 0;
    return OpenProcessToken(process, TOKEN_QUERY, &token) &&
           GetTokenInformation(token.get(), TokenElevation, &elevation, sizeof(elevation), &size) &&
           elevation.TokenIsElevated != 0;
}

inline bool is_process_elevated()
{
    static const bool elevated = is_token_elevated(GetCurrentProcess());
    return elevated;
}

inline bool IsProcessOfWindowElevated(HWND window)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    wil::unique_handle process{ pid ? OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) : nullptr };
    return process && is_token_elevated(process.get());
}
