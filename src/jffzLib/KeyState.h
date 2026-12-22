#pragma once

#include <atomic>
#include <functional>

// Follows whether any of the keys is held down, through a keyboard hook that only runs while enabled.
// There can be one instance per set of keys.
template<int... keys>
class KeyState
{
public:
    explicit KeyState(std::function<void()> onChanged)
    {
        s_onChanged = std::move(onChanged);
    }

    bool state() const noexcept { return s_state; }

    void enable()
    {
        if (!s_hook)
        {
            s_hook = SetWindowsHookExW(WH_KEYBOARD_LL, HookProc, GetModuleHandleW(nullptr), 0);
        }
        s_state = (((GetAsyncKeyState(keys) & 0x8000) || ...));
    }

    void disable()
    {
        if (s_hook)
        {
            UnhookWindowsHookEx(s_hook);
            s_hook = nullptr;
            setState(false);
        }
    }

    static void setState(bool state)
    {
        if (s_state.exchange(state) != state && s_onChanged)
        {
            s_onChanged();
        }
    }

private:
    inline static HHOOK s_hook = nullptr;
    inline static std::atomic<bool> s_state = false;
    inline static std::function<void()> s_onChanged;

    static LRESULT CALLBACK HookProc(int code, WPARAM wParam, LPARAM lParam)
    {
        if (code == HC_ACTION && (wParam == WM_KEYDOWN || wParam == WM_KEYUP))
        {
            const DWORD key = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam)->vkCode;
            if (((key == keys) || ...))
            {
                setState(wParam == WM_KEYDOWN);
            }
        }
        return CallNextHookEx(s_hook, code, wParam, lParam);
    }
};
