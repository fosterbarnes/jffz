#include "pch.h"
#include "SettingsWindow.h"

#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/process_path.h>
#include <jffzLib/common/winapi_error.h>

void SettingsWindow::Open()
{
    if (const HWND window = Find())
    {
        ShowWindow(window, IsIconic(window) ? SW_RESTORE : SW_SHOW);
        SetForegroundWindow(window);
        return;
    }

    if (m_process.hProcess && WaitForSingleObject(m_process.hProcess, 0) == WAIT_TIMEOUT)
    {
        return; // still starting
    }

    // Settings closes itself when this process ends.
    const std::wstring path = get_module_folderpath() + L"\\" + Constants::SettingsExeName;
    std::wstring command = L"\"" + path + L"\" " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW startup{ sizeof(startup) };
    m_process.reset();
    if (!CreateProcessW(path.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &m_process))
    {
        Logger::error(L"Failed to open Settings. {}", get_last_error_or_default(GetLastError()));
        return;
    }

    AllowSetForegroundWindow(m_process.dwProcessId);
}

void SettingsWindow::Close()
{
    if (!m_process.hProcess)
    {
        return;
    }

    if (const HWND window = Find())
    {
        PostMessageW(window, WM_CLOSE, 0, 0);
    }
    if (WaitForSingleObject(m_process.hProcess, 1500) == WAIT_TIMEOUT)
    {
        TerminateProcess(m_process.hProcess, 0);
    }
    m_process.reset();
}

HWND SettingsWindow::Find() const
{
    struct Search
    {
        DWORD pid;
        HWND window;
    } search{ m_process.dwProcessId, nullptr };

    if (search.pid && WaitForSingleObject(m_process.hProcess, 0) == WAIT_TIMEOUT)
    {
        EnumWindows([](HWND window, LPARAM param) -> BOOL {
            auto& search = *reinterpret_cast<Search*>(param);
            DWORD pid = 0;
            GetWindowThreadProcessId(window, &pid);
            if (pid == search.pid && IsWindowVisible(window) && !GetWindow(window, GW_OWNER))
            {
                search.window = window;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&search));
    }
    return search.window;
}
