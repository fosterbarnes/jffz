#include "pch.h"
#include "EngineApp.h"

#include <array>

#include <jffzLib/common/dpi_aware.h>
#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/winapi_error.h>

#include <jffzLib/WinHookEventIDs.h>
#include <jffzLib/Settings.h>

EngineApp::EngineApp()
{
    DPIAware::EnableDPIAwarenessForThisProcess();

    InitializeWinhookEventIds();
    m_app = Makejffz(reinterpret_cast<HINSTANCE>(&__ImageBase), std::bind(&EngineApp::Quit, this));

    m_mainThreadId = GetCurrentThreadId();
    m_exitEventWaiter.start(Constants::ExitEngineEvent, [&](DWORD err) {
        if (err == ERROR_SUCCESS)
        {
            Quit();
        }
    });

    InitHooks();

    s_instance = this;
}

EngineApp::~EngineApp()
{
    if (m_app)
    {
        m_app->Destroy();
        m_app = nullptr;

        if (s_llKeyboardHook)
        {
            if (UnhookWindowsHookEx(s_llKeyboardHook))
            {
                s_llKeyboardHook = nullptr;
            }
        }

        m_staticWinEventHooks.erase(std::remove_if(begin(m_staticWinEventHooks),
                                                   end(m_staticWinEventHooks),
                                                   [](const HWINEVENTHOOK hook) {
                                                       return UnhookWinEvent(hook);
                                                   }),
                                    end(m_staticWinEventHooks));
        if (m_objectLocationWinEventHook)
        {
            if (UnhookWinEvent(m_objectLocationWinEventHook))
            {
                m_objectLocationWinEventHook = nullptr;
            }
        }
    }
}

void EngineApp::Run()
{
    if (m_app)
    {
        m_app->Run();
    }
}

void EngineApp::InitHooks()
{
    s_llKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), NULL);
    if (!s_llKeyboardHook)
    {
        const auto message = L"Failed to install the keyboard listener. " + get_last_error_or_default(GetLastError());
        Logger::error(L"{}", message);
        MessageBoxW(NULL, message.c_str(), Constants::AppName, MB_OK | MB_ICONERROR);
    }

    std::array<DWORD, 7> events_to_subscribe = {
        EVENT_SYSTEM_MOVESIZESTART,
        EVENT_SYSTEM_MOVESIZEEND,
        EVENT_OBJECT_NAMECHANGE,
        EVENT_OBJECT_UNCLOAKED,
        EVENT_OBJECT_SHOW,
        EVENT_OBJECT_CREATE,
        EVENT_OBJECT_DESTROY
    };
    for (const auto event : events_to_subscribe)
    {
        auto hook = SetWinEventHook(event, event, nullptr, WinHookProc, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        if (hook)
        {
            m_staticWinEventHooks.emplace_back(hook);
        }
        else
        {
            MessageBoxW(NULL,
                        L"Failed to install Windows event listener.",
                        Constants::AppName,
                        MB_OK | MB_ICONERROR);
        }
    }
}

void EngineApp::Quit() noexcept
{
    PostThreadMessage(m_mainThreadId, WM_QUIT, 0, 0);
}

void EngineApp::HandleWinHookEvent(WinHookEvent* data) noexcept
{
    auto callback = m_app.as<IjffzCallback>();
    switch (data->event)
    {
    case EVENT_SYSTEM_MOVESIZESTART:
    {
        callback->HandleWinHookEvent(data);
        if (!m_objectLocationWinEventHook)
        {
            m_objectLocationWinEventHook = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,
                                                           EVENT_OBJECT_LOCATIONCHANGE,
                                                           nullptr,
                                                           WinHookProc,
                                                           0,
                                                           0,
                                                           WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        }
    }
    break;

    case EVENT_SYSTEM_MOVESIZEEND:
    {
        if (UnhookWinEvent(m_objectLocationWinEventHook))
        {
            m_objectLocationWinEventHook = nullptr;
        }
        callback->HandleWinHookEvent(data);
    }
    break;

    case EVENT_OBJECT_LOCATIONCHANGE:
    {
        callback->HandleWinHookEvent(data);
    }
    break;

    case EVENT_OBJECT_NAMECHANGE:
    {
        // The accessibility name of the desktop window changes whenever the user
        // switches virtual desktops.
        if (data->hwnd == GetDesktopWindow())
        {
            m_app.as<IjffzCallback>()->VirtualDesktopChanged();
        }
    }
    break;

    case EVENT_OBJECT_UNCLOAKED:
    case EVENT_OBJECT_SHOW:
    case EVENT_OBJECT_CREATE:
    case EVENT_OBJECT_DESTROY:
    {
        callback->HandleWinHookEvent(data);
    }
    break;

    default:
        break;
    }
}

intptr_t EngineApp::HandleKeyboardHookEvent(LowlevelKeyboardEvent* data) noexcept
{
    auto callback = m_app.as<IjffzCallback>();
    if (data->wParam == WM_KEYUP || data->wParam == WM_SYSKEYUP)
    {
        return callback->OnKeyUp(data->lParam);
    }

    return callback->OnKeyDown(data->lParam);
}
