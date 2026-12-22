#include "pch.h"
#include "EngineProcess.h"
#include "EngineRestartPolicy.h"

#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/process_path.h>
#include <jffzLib/common/winapi_error.h>

#include <objbase.h>
#include <shellapi.h>
#include <WtsApi32.h>

#pragma comment(lib, "Wtsapi32.lib")

namespace
{
    wil::unique_process_handle LaunchEngine()
    {
        // The full path, because the current directory can change before a restart.
        const std::wstring path = get_module_folderpath() + L"\\" + Constants::EngineExeName;
        const std::wstring arguments = std::to_wstring(GetCurrentProcessId());

        SHELLEXECUTEINFOW sei{ sizeof(sei) };
        sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
        sei.lpFile = path.c_str();
        sei.nShow = SW_SHOWNORMAL;
        sei.lpParameters = arguments.c_str();
        if (!ShellExecuteExW(&sei))
        {
            Logger::error(L"Failed to start the engine. {}", get_last_error_or_default(GetLastError()));
            return {};
        }

        return wil::unique_process_handle{ sei.hProcess };
    }

    void SendExitEvent()
    {
        wil::unique_event_nothrow exitEvent{ CreateEventW(nullptr, false, false, Constants::ExitEngineEvent) };
        if (!exitEvent)
        {
            Logger::warn(L"Failed to create exitEvent. {}", get_last_error_or_default(GetLastError()));
            return;
        }

        Logger::trace(L"Signaled exitEvent");
        if (!SetEvent(exitEvent.get()))
        {
            Logger::warn(L"Failed to signal exitEvent. {}", get_last_error_or_default(GetLastError()));
        }
        ResetEvent(exitEvent.get());
    }

    // Shown by Windows itself, so the watch thread never waits for the answer.
    void ShowGaveUpMessage()
    {
        wchar_t title[] = L"JustFuckingFancyZones";
        wchar_t message[] = L"JustFuckingFancyZones keeps stopping, so windows won't snap to zones right now.\n\n"
                            L"To try again, turn it off and on in Settings, or restart it.";
        DWORD response = 0;
        if (!WTSSendMessageW(WTS_CURRENT_SERVER_HANDLE,
                             WTS_CURRENT_SESSION,
                             title,
                             sizeof(title) - sizeof(wchar_t),
                             message,
                             sizeof(message) - sizeof(wchar_t),
                             MB_OK | MB_ICONERROR,
                             0,
                             &response,
                             FALSE))
        {
            Logger::warn(L"Failed to show the error message. {}", get_last_error_or_default(GetLastError()));
        }
    }
}

void EngineProcess::Start()
{
    if (m_watchThread.joinable())
    {
        return;
    }

    if (!m_stopEvent && !m_stopEvent.try_create(wil::EventOptions::ManualReset, nullptr))
    {
        Logger::error(L"Failed to create the stop event. {}", get_last_error_or_default(GetLastError()));
        m_process = LaunchEngine();
        return;
    }

    m_stopEvent.ResetEvent();
    m_process = LaunchEngine();
    m_watchThread = std::thread([this] { Watch(); });
}

void EngineProcess::Stop()
{
    if (m_watchThread.joinable())
    {
        m_stopEvent.SetEvent();
        m_watchThread.join();
    }

    if (!m_process)
    {
        return;
    }

    if (WaitForSingleObject(m_process.get(), 0) == WAIT_TIMEOUT)
    {
        SendExitEvent();
        if (WaitForSingleObject(m_process.get(), 1500) == WAIT_TIMEOUT)
        {
            TerminateProcess(m_process.get(), 0);
        }
    }
    m_process.reset();
}

void EngineProcess::Watch()
{
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    const auto uninitializeCom = wil::scope_exit([comResult] {
        if (SUCCEEDED(comResult))
        {
            CoUninitialize();
        }
    });

    EngineRestartPolicy policy;
    while (true)
    {
        if (m_process)
        {
            const HANDLE handles[] = { m_stopEvent.get(), m_process.get() };
            if (WaitForMultipleObjects(ARRAYSIZE(handles), handles, FALSE, INFINITE) != WAIT_OBJECT_0 + 1)
            {
                return;
            }

            DWORD exitCode = 0;
            GetExitCodeProcess(m_process.get(), &exitCode);
            m_process.reset();
            Logger::warn(L"The engine stopped unexpectedly, exit code {:#x}", exitCode);
        }

        if (!WaitForOtherEngine())
        {
            return;
        }

        const auto delay = policy.OnStopped(EngineRestartPolicy::Clock::now());
        if (!delay)
        {
            Logger::error(L"The engine keeps stopping, not starting it again");
            ShowGaveUpMessage();
            return;
        }

        // Starting a process while Windows shuts down shows an error. Shutdown can also be canceled.
        std::chrono::milliseconds wait = *delay;
        do
        {
            if (WaitForStop(wait))
            {
                return;
            }
            wait = std::chrono::seconds(1);
        } while (GetSystemMetrics(SM_SHUTTINGDOWN));

        Logger::info(L"Starting the engine again");
        m_process = LaunchEngine();
    }
}

// Only one engine runs per session, and Microsoft's FancyZones counts too: ours exits at once while
// that one runs. Waits until it is gone. Returns false when Stop() was called meanwhile.
bool EngineProcess::WaitForOtherEngine()
{
    wil::unique_mutex_nothrow mutex{ OpenMutexW(SYNCHRONIZE, FALSE, Constants::EngineMutex) };
    if (!mutex)
    {
        return true;
    }

    DWORD result = WaitForSingleObject(mutex.get(), 0);
    if (result == WAIT_TIMEOUT)
    {
        Logger::info(L"Another engine is running, waiting for it to close");
        const HANDLE handles[] = { m_stopEvent.get(), mutex.get() };
        result = WaitForMultipleObjects(ARRAYSIZE(handles), handles, FALSE, INFINITE);
        if (result == WAIT_OBJECT_0)
        {
            return false;
        }
    }

    ReleaseMutex(mutex.get());
    return true;
}

bool EngineProcess::WaitForStop(std::chrono::milliseconds timeout) const
{
    return m_stopEvent.wait(static_cast<DWORD>(timeout.count()));
}
