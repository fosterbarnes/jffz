#include "pch.h"
#include "WindowProcessing.h"

#include <jffzLib/WindowProperties.h>
#include <jffzLib/Settings.h>
#include <jffzLib/VirtualDesktop.h>
#include <jffzLib/WindowUtils.h>

jffzWindowProcessing::ProcessabilityType jffzWindowProcessing::DefineWindowType(HWND window) noexcept
{
    const bool windowMinimized = IsIconic(window);
    if (windowMinimized)
    {
        return ProcessabilityType::Minimized;
    }

    auto style = GetWindowLong(window, GWL_STYLE);
    auto exStyle = GetWindowLong(window, GWL_EXSTYLE);

    if (!jffzWindowUtils::HasStyle(style, WS_VISIBLE))
    {
        return ProcessabilityType::NotVisible;
    }

    if (jffzWindowUtils::HasStyle(exStyle, WS_EX_TOOLWINDOW))
    {
        return ProcessabilityType::ToolWindow;
    }

    if (!jffzWindowUtils::IsRoot(window))
    {
        // child windows such as buttons, combo boxes, etc.
        return ProcessabilityType::NonRootWindow;
    }

    bool isPopup = jffzWindowUtils::HasStyle(style, WS_POPUP);
    bool hasThickFrame = jffzWindowUtils::HasStyle(style, WS_THICKFRAME);
    bool hasCaption = jffzWindowUtils::HasStyle(style, WS_CAPTION);
    bool hasMinimizeMaximizeButtons = jffzWindowUtils::HasStyle(style, WS_MINIMIZEBOX) || jffzWindowUtils::HasStyle(style, WS_MAXIMIZEBOX);
    if (isPopup && !(hasThickFrame && (hasCaption || hasMinimizeMaximizeButtons)))
    {
        // popup windows we want to snap: e.g. Calculator, Telegram
        // popup windows we don't want to snap: start menu, notification popup, tray window, etc.
        // WS_CAPTION, WS_MINIMIZEBOX, WS_MAXIMIZEBOX are used for filtering out menus,
        // e.g., in Edge "Running as admin" menu.
        return ProcessabilityType::NonProcessablePopupWindow;
    }

    // allow child windows
    auto hasOwner = jffzWindowUtils::HasVisibleOwner(window);
    if (hasOwner && !jffzSettings::settings().allowSnapChildWindows)
    {
        return ProcessabilityType::ChildWindow;
    }

    if (jffzWindowUtils::IsExcluded(window))
    {
        return ProcessabilityType::Excluded;
    }

    // Switch between virtual desktops results with posting same windows messages that also indicate
    // creation of new window. We need to check if window being processed is on currently active desktop.
    if (!VirtualDesktop::instance().IsWindowOnCurrentDesktop(window))
    {
        return ProcessabilityType::NotCurrentVirtualDesktop;
    }

    return ProcessabilityType::Processable;
}

bool jffzWindowProcessing::IsProcessableAutomatically(HWND window) noexcept
{
    auto type = DefineWindowType(window);
    if (type != ProcessabilityType::Processable)
    {
        return false;
    }

    // PowerToys Workspaces has already put this window where the user wants it.
    if (GetPropW(window, L"PowerToys_LaunchedByWorkspaces"))
    {
        return false;
    }

    return true;
}

bool jffzWindowProcessing::IsProcessableManually(HWND window) noexcept
{
    auto type = DefineWindowType(window);
    return type == ProcessabilityType::Processable;
}
