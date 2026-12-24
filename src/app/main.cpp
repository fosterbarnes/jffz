#include "pch.h"
#include "App.h"

#include <jffzLib/common/constants.h>
#include <jffzLib/common/elevation.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/window.h>
#include <jffzLib/common/winapi_error.h>
#include <jffzLib/Legacy.h>
#include <jffzLib/Startup.h>

namespace
{
    // The installer and uninstaller run this first, so no file is in use.
    constexpr std::wstring_view CloseArgument = L"--close";
    // The installer runs this after copying files, so an update works even if the app isn't opened.
    constexpr std::wstring_view UpgradeArgument = L"--upgrade";
    constexpr std::wstring_view ElevatedArgument = L"--elevated";
    // The uninstaller runs this.
    constexpr std::wstring_view NoStartupArgument = L"--no-startup";

    // The startup task runs before the desktop is there. The admin prompt and the engine's virtual
    // desktops need Explorer. Gives up after a while, for a PC that uses another shell.
    void WaitForDesktop()
    {
        for (int attempt = 0; attempt < 300 && !(GetShellWindow() && FindWindowW(L"Shell_TrayWnd", nullptr)); ++attempt)
        {
            Sleep(100);
        }
    }

    // Returns false when the user declines the Windows prompt.
    bool StartElevated()
    {
        const auto path = wil::GetModuleFileNameW<std::wstring>();
        SHELLEXECUTEINFOW info{ sizeof(info) };
        info.lpVerb = L"runas";
        info.lpFile = path.c_str();
        info.lpParameters = ElevatedArgument.data();
        info.nShow = SW_SHOWNORMAL;
        return ShellExecuteExW(&info);
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR commandLine, int)
try
{
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    const std::wstring_view argument = commandLine;

    if (argument == CloseArgument)
    {
        Legacy::CloseOldApp();
        App::CloseRunningApp();
        return 0;
    }

    // Before anything creates the settings folder.
    const std::wstring upgraded = Legacy::Upgrade();
    Logger::init(L"app");
    if (!upgraded.empty())
    {
        Logger::info(L"{}", upgraded);
    }
    if (argument == UpgradeArgument)
    {
        return 0;
    }

    if (argument == NoStartupArgument)
    {
        Startup::Set(false);
        return 0;
    }

    wil::unique_mutex_nothrow mutex{ CreateMutexW(nullptr, TRUE, Constants::AppMutex) };
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS)
    {
        App::OpenSettingsOfRunningApp();
        return 0;
    }

    WaitForDesktop();

    AppSettings settings;
    const bool firstRun = !AppSettings::Exists();
    if (firstRun)
    {
        settings.Save();
    }
    else
    {
        settings.Load();
        Startup::Repair();
        if (settings.startup != Startup::IsOn())
        {
            // Changed outside the app, such as with a startup manager.
            settings.startup = !settings.startup;
            settings.Save();
        }
    }

    if (settings.runElevated && !is_process_elevated() && argument != ElevatedArgument)
    {
        mutex.reset();
        if (StartElevated())
        {
            return 0;
        }
        mutex.reset(CreateMutexW(nullptr, TRUE, Constants::AppMutex));
    }

    App app(settings);
    if (firstRun)
    {
        app.OpenSettings();
    }
    return run_message_loop();
}
catch (...)
{
    const auto error = wil::ResultFromCaughtException();
    Logger::critical(L"Stopped with {:#x}", static_cast<unsigned>(error));
    MessageBoxW(nullptr, get_last_error_or_default(error).c_str(), Constants::AppName, MB_OK | MB_ICONERROR);
    return error;
}
