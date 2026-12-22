#include "pch.h"
#include "App.h"

#include <jffzLib/common/CloseApp.h>
#include <jffzLib/common/constants.h>
#include <jffzLib/common/elevation.h>
#include <jffzLib/common/FileWatcher.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/window.h>
#include <jffzLib/common/winapi_error.h>
#include <jffzLib/Startup.h>

namespace
{
    constexpr wchar_t WindowClass[] = L"jffzTrayWindow";

    enum Message : UINT
    {
        IconMessage = WM_APP,
        SettingsChanged,
    };

    enum Command : UINT
    {
        OpenEditorCommand = 1,
        OpenSettingsCommand,
        CloseCommand,
    };

    constexpr UINT_PTR ClickTimer = 1;

    void ToggleLayoutEditor()
    {
        wil::unique_event_nothrow event{ OpenEventW(EVENT_MODIFY_STATE, FALSE, Constants::ToggleEditorEvent) };
        if (!event || !SetEvent(event.get()))
        {
            Logger::warn(L"Failed to open the layout editor. {}", get_last_error_or_default(GetLastError()));
        }
    }
}

App::App(const AppSettings& settings) :
    m_settings(settings),
    m_taskbarCreated(RegisterWindowMessageW(L"TaskbarCreated"))
{
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    const HICON icon = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED));

    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = instance;
    windowClass.hIcon = icon;
    windowClass.lpszClassName = WindowClass;
    RegisterClassW(&windowClass);
    m_window = CreateWindowExW(0, WindowClass, Constants::AppName, WS_OVERLAPPEDWINDOW | WS_POPUP, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, instance, this);
    THROW_LAST_ERROR_IF_NULL(m_window);

    // When this app is elevated, a second, normal start still has to reach it.
    ChangeWindowMessageFilterEx(m_window, WM_COMMAND, MSGFLT_ALLOW, nullptr);

    m_icon.cbSize = sizeof(m_icon);
    m_icon.hWnd = m_window;
    m_icon.uID = 1;
    m_icon.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
    m_icon.uCallbackMessage = IconMessage;
    m_icon.hIcon = icon;
    const std::wstring tip = (is_process_elevated() ? L"[Administrator]: " : L"") + std::wstring(Constants::AppName) + L" " APP_VERSION_TEXT;
    wcscpy_s(m_icon.szTip, tip.c_str());
    AddIcon();

    ApplySettings();
    m_settingsWatcher = std::make_unique<FileWatcher>(AppSettings::FileName(), [window = m_window] {
        PostMessageW(window, SettingsChanged, 0, 0);
    });
}

App::~App()
{
    m_engine.Stop();
}

void App::OpenSettingsOfRunningApp()
{
    // The running app may still be starting.
    for (int attempt = 0; attempt < 20; ++attempt)
    {
        if (const HWND window = FindWindowW(WindowClass, nullptr))
        {
            AllowSetForegroundWindow(ASFW_ANY);
            PostMessageW(window, WM_COMMAND, OpenSettingsCommand, 0);
            return;
        }
        Sleep(100);
    }
}

void App::CloseRunningApp()
{
    if (const HWND window = FindWindowW(WindowClass, nullptr))
    {
        CloseApp(window, WM_COMMAND, CloseCommand);
    }
}

void App::ApplySettings()
{
    if (m_settings.enabled)
    {
        m_engine.Start();
    }
    else
    {
        m_engine.Stop();
    }

    if (m_settings.startup != Startup::IsOn())
    {
        Startup::Set(m_settings.startup);
    }
}

LRESULT CALLBACK App::WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_NCCREATE)
    {
        const auto app = GetWindowCreateParam<App*>(lparam);
        app->m_window = window;
        StoreWindowParam(window, app);
    }

    const auto app = GetWindowParam<App*>(window);
    return app ? app->HandleMessage(message, wparam, lparam) : DefWindowProcW(window, message, wparam, lparam);
}

LRESULT App::HandleMessage(UINT message, WPARAM wparam, LPARAM lparam)
{
    LRESULT result = 0;
    if (handle_session_end_message(m_window, message, wparam, lparam, result, m_systemSessionEnding))
    {
        return result;
    }

    switch (message)
    {
    case WM_CLOSE:
        DestroyWindow(m_window);
        return 0;

    case WM_DESTROY:
        // Windows closes everything itself when the session ends, and waiting here would delay it.
        if (!m_systemSessionEnding)
        {
            Shell_NotifyIconW(NIM_DELETE, &m_icon);
            m_settingsWindow.Close();
        }
        PostQuitMessage(0);
        return 0;

    case WM_COMMAND:
        OnCommand(LOWORD(wparam));
        return 0;

    case WM_TIMER:
        KillTimer(m_window, ClickTimer);
        OpenSettings();
        return 0;

    case IconMessage:
        OnIconMessage(static_cast<UINT>(lparam));
        return 0;

    case SettingsChanged:
        m_settings.Load();
        ApplySettings();
        return 0;

    case WM_WINDOWPOSCHANGING:
        // Adding the icon fails while Explorer isn't ready. Explorer sends this once it is.
        if (!m_iconAdded)
        {
            AddIcon();
        }
        break;
    }

    if (message == m_taskbarCreated)
    {
        AddIcon();
        return 0;
    }
    return DefWindowProcW(m_window, message, wparam, lparam);
}

void App::AddIcon()
{
    m_iconAdded = Shell_NotifyIconW(NIM_ADD, &m_icon);
}

void App::OnIconMessage(UINT message)
{
    switch (message)
    {
    case WM_LBUTTONUP:
        // Waits, so a double click opens Settings only once.
        SetTimer(m_window, ClickTimer, GetDoubleClickTime(), nullptr);
        break;

    case WM_LBUTTONDBLCLK:
        KillTimer(m_window, ClickTimer);
        OpenSettings();
        break;

    case WM_RBUTTONUP:
    case WM_CONTEXTMENU:
    {
        const wil::unique_hmenu menu{ CreatePopupMenu() };
        AppendMenuW(menu.get(), MF_STRING, OpenEditorCommand, L"Open layout editor");
        AppendMenuW(menu.get(), MF_STRING, OpenSettingsCommand, L"Settings");
        AppendMenuW(menu.get(), MF_STRING, CloseCommand, L"Close");

        POINT cursor;
        GetCursorPos(&cursor);
        SetForegroundWindow(m_window); // otherwise the menu stays open when clicking elsewhere
        TrackPopupMenu(menu.get(), TPM_CENTERALIGN | TPM_BOTTOMALIGN, cursor.x, cursor.y, 0, m_window, nullptr);
        break;
    }
    }
}

void App::OnCommand(UINT command)
{
    switch (command)
    {
    case OpenEditorCommand:
        ToggleLayoutEditor();
        break;
    case OpenSettingsCommand:
        OpenSettings();
        break;
    case CloseCommand:
        DestroyWindow(m_window);
        break;
    }
}
