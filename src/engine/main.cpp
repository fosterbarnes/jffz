#include "pch.h"
#include "EngineApp.h"

#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/window.h>
#include <jffzLib/common/winapi_error.h>

namespace
{
    // The app passes its process id, so the engine closes even when the app is killed.
    void QuitWhenAppCloses(DWORD appPid)
    {
        wil::unique_process_handle app{ OpenProcess(SYNCHRONIZE, FALSE, appPid) };
        if (!app)
        {
            Logger::error(L"Failed to open the app's process. {}", get_last_error_or_default(GetLastError()));
        }

        std::thread([app = std::move(app), mainThreadId = GetCurrentThreadId()] {
            if (app)
            {
                WaitForSingleObject(app.get(), INFINITE);
            }

            Logger::info(L"The app closed");
            PostThreadMessageW(mainThreadId, WM_QUIT, 0, 0);
        }).detach();
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR commandLine, int)
{
    winrt::init_apartment();
    Logger::init(L"engine");

    wil::unique_mutex_nothrow mutex{ CreateMutexW(nullptr, TRUE, Constants::EngineMutex) };
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        Logger::warn(L"Another engine is already running");
        return 0;
    }

    // Creates the message queue, so WM_QUIT can't get lost.
    MSG message;
    PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);

    if (const DWORD appPid = wcstoul(commandLine, nullptr, 10))
    {
        QuitWhenAppCloses(appPid);
    }

    EngineApp app;
    app.Run();

    return run_message_loop();
}
