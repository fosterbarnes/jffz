#pragma once

#include <Windows.h>

// GDI+ headers trigger warning 4458, declaration hides class member.
#pragma warning(push)
#pragma warning(disable : 4458)
#include "gdiplus.h"
#pragma warning(pop)

#include <string>
#include <vector>

namespace jffzWindowUtils
{
    bool IsWindowMaximized(HWND window) noexcept;
    bool HasVisibleOwner(HWND window) noexcept;
    bool IsRoot(HWND window) noexcept;

    constexpr bool HasStyle(LONG style, LONG styleToCheck) noexcept
    {
        return ((style & styleToCheck) == styleToCheck);
    }

    bool IsProcessOfWindowElevated(HWND window); // If HWND is already dead, we assume it wasn't elevated

    bool IsExcluded(HWND window);
    bool IsExcludedByUser(const HWND& hwnd, const std::wstring& processPath) noexcept;
    bool IsExcludedByDefault(const HWND& hwnd, const std::wstring& processPath) noexcept;

    void SwitchToWindow(HWND window) noexcept;
    void SizeWindowToRect(HWND window, RECT rect, BOOL snapZone = true) noexcept; // Parameter rect must be in screen coordinates (e.g. obtained from GetWindowRect)
    void SaveWindowSizeAndOrigin(HWND window) noexcept;
    void RestoreWindowSize(HWND window) noexcept;
    void RestoreWindowOrigin(HWND window) noexcept;
    void MakeWindowTransparent(HWND window);
    RECT AdjustRectForSizeWindowToRect(HWND window, RECT rect, HWND windowOfRect) noexcept; // Parameter rect is in windowOfRect coordinates

    void DisableRoundCorners(HWND window) noexcept;
    void ResetRoundCornersPreference(HWND window) noexcept;

    bool IsCursorTypeIndicatingSizeEvent();
}
