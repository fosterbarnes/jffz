#pragma once

#include <windows.h>

struct LowlevelKeyboardEvent
{
    KBDLLHOOKSTRUCT* lParam;
    WPARAM wParam;
};

struct WinHookEvent
{
    DWORD event;
    HWND hwnd;
    LONG idObject;
    LONG idChild;
    DWORD idEventThread;
    DWORD dwmsEventTime;
};
