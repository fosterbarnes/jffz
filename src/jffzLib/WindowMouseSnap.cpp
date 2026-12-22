#include "pch.h"
#include "WindowMouseSnap.h"

#include <jffzLib/data/AppZoneHistory.h>
#include <jffzLib/WindowProcessing.h>
#include <jffzLib/WindowProperties.h>
#include <jffzLib/Settings.h>
#include <jffzLib/WindowUtils.h>
#include <jffzLib/WorkArea.h>

#include <jffzLib/common/elevation.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/winapi_error.h>

WindowMouseSnap::WindowMouseSnap(HWND window, const std::unordered_map<HMONITOR, std::unique_ptr<WorkArea>>& activeWorkAreas) :
    m_window(window),
    m_activeWorkAreas(activeWorkAreas),
    m_currentWorkArea(nullptr),
    m_snappingMode(false)
{
    m_windowProperties.hasNoVisibleOwner = !jffzWindowUtils::HasVisibleOwner(m_window);
}

WindowMouseSnap::~WindowMouseSnap()
{
    ResetWindowTransparency();
}

std::unique_ptr<WindowMouseSnap> WindowMouseSnap::Create(HWND window, const std::unordered_map<HMONITOR, std::unique_ptr<WorkArea>>& activeWorkAreas)
{
    if (jffzWindowUtils::IsCursorTypeIndicatingSizeEvent() || !jffzWindowProcessing::IsProcessableManually(window))
    {
        return nullptr;
    }

    // Windows doesn't let a normal process move the windows of an elevated one.
    if (!is_process_elevated() && IsProcessOfWindowElevated(window))
    {
        return nullptr;
    }

    return std::unique_ptr<WindowMouseSnap>(new WindowMouseSnap(window, activeWorkAreas));
}

bool WindowMouseSnap::MoveSizeStart(HMONITOR monitor, bool isSnapping)
{
    auto iter = m_activeWorkAreas.find(monitor);
    if (iter == end(m_activeWorkAreas))
    {
        return false;
    }

    m_currentWorkArea = iter->second.get();

    SwitchSnappingMode(isSnapping);

    if (m_currentWorkArea)
    {
        m_currentWorkArea->Unsnap(m_window);
    }

    return true;
}

void WindowMouseSnap::MoveSizeUpdate(HMONITOR monitor, POINT const& ptScreen, bool isSnapping, bool isSelectManyZonesState)
{
    // Enter snapping mode before calculating highlights. The transition resets m_highlightedZones;
    // doing it after Update discards the zone selected by the first Shift-triggered update and makes
    // snapping depend on an otherwise unnecessary second mouse move.
    SwitchSnappingMode(isSnapping);

    auto iter = m_activeWorkAreas.find(monitor);
    if (isSnapping && iter != m_activeWorkAreas.end())
    {
        // The drag has moved to a different monitor.
        // Change work area
        if (iter->second.get() != m_currentWorkArea)
        {
            m_highlightedZones.Reset();

            if (m_currentWorkArea)
            {
                if (!jffzSettings::settings().showZonesOnAllMonitors)
                {
                    m_currentWorkArea->HideZones();
                }
                else
                {
                    m_currentWorkArea->ShowZones({}, m_window);
                }
            }

            m_currentWorkArea = iter->second.get();
        }

        if (m_currentWorkArea)
        {
            POINT ptClient = ptScreen;
            MapWindowPoints(nullptr, m_currentWorkArea->GetWorkAreaWindow(), &ptClient, 1);
            const bool redraw = m_highlightedZones.Update(m_currentWorkArea->GetLayout().get(), ptClient, isSelectManyZonesState);
            if (redraw)
            {
                m_currentWorkArea->ShowZones(m_highlightedZones.Zones(), m_window);
            }
        }
    }
}

void WindowMouseSnap::MoveSizeEnd()
{
    if (m_snappingMode)
    {
        if (jffzWindowUtils::IsWindowMaximized(m_window))
        {
            // Abort the zoning, this is a Chromium based tab that is merged back with an existing window
            // or if the window is maximized by Windows when the cursor hits the screen top border
        }
        else if (m_currentWorkArea)
        {
            m_currentWorkArea->Snap(m_window, m_highlightedZones.Zones());
        }
    }
    else
    {
        jffzWindowUtils::ResetRoundCornersPreference(m_window);
        if (jffzSettings::settings().restoreSize)
        {
            if (jffzWindowUtils::IsCursorTypeIndicatingSizeEvent())
            {
                ::RemoveProp(m_window, ZonedWindowProperties::PropertyRestoreSizeID);
            }
            else if (!jffzWindowUtils::IsWindowMaximized(m_window))
            {
                jffzWindowUtils::RestoreWindowSize(m_window);
            }
        }
    }

    SwitchSnappingMode(false);
}

void WindowMouseSnap::Abort()
{
    // End the drag WITHOUT snapping the window into a zone. Used when the dragged
    // window is destroyed mid-drag: snapping a now-dead HWND would corrupt zone
    // state, so we only tear down the overlays, highlights, and transparency.
    SwitchSnappingMode(false);
}

void WindowMouseSnap::SwitchSnappingMode(bool isSnapping)
{
    if (!m_snappingMode && isSnapping) // turn on
    {
        m_highlightedZones.Reset();
        SetWindowTransparency();

        if (jffzSettings::settings().showZonesOnAllMonitors)
        {
            for (const auto& [_, workArea] : m_activeWorkAreas)
            {
                if (workArea)
                {
                    workArea->ShowZones({}, m_window);
                }
            }
        }
        else if (m_currentWorkArea)
        {
            m_currentWorkArea->ShowZones({}, m_window);
        }

        if (m_currentWorkArea)
        {
            m_currentWorkArea->Unsnap(m_window);
        }
    }
    else if (m_snappingMode && !isSnapping) // turn off
    {
        ResetWindowTransparency();
        m_highlightedZones.Reset();

        // Hide all layouts (regardless of settings)
        for (auto& [_, workArea] : m_activeWorkAreas)
        {
            if (workArea)
            {
                workArea->HideZones();
            }
        }

        if (m_currentWorkArea)
        {
        }
    }

    m_snappingMode = isSnapping;
}

void WindowMouseSnap::SetWindowTransparency()
{
    if (jffzSettings::settings().makeDraggedWindowTransparent)
    {
        m_windowProperties.exstyle = GetWindowLong(m_window, GWL_EXSTYLE);

        SetWindowLong(m_window, GWL_EXSTYLE, m_windowProperties.exstyle | WS_EX_LAYERED);

        if (!GetLayeredWindowAttributes(m_window, &m_windowProperties.crKey, &m_windowProperties.alpha, &m_windowProperties.dwFlags))
        {
            Logger::error(L"Window transparency: GetLayeredWindowAttributes failed, {}", get_last_error_or_default(GetLastError()));
            return;
        }

        if (!SetLayeredWindowAttributes(m_window, 0, (255 * 50) / 100, LWA_ALPHA))
        {
            Logger::error(L"Window transparency: SetLayeredWindowAttributes failed, {}", get_last_error_or_default(GetLastError()));
            return;
        }

        m_windowProperties.transparencySet = true;
    }
}

void WindowMouseSnap::ResetWindowTransparency()
{
    if (jffzSettings::settings().makeDraggedWindowTransparent && m_windowProperties.transparencySet)
    {
        bool reset = true;
        if (!SetLayeredWindowAttributes(m_window, m_windowProperties.crKey, m_windowProperties.alpha, m_windowProperties.dwFlags))
        {
            Logger::error(L"Window transparency: SetLayeredWindowAttributes failed, {}", get_last_error_or_default(GetLastError()));
            reset = false;
        }

        if (SetWindowLong(m_window, GWL_EXSTYLE, m_windowProperties.exstyle) == 0)
        {
            Logger::error(L"Window transparency: SetWindowLong failed, {}", get_last_error_or_default(GetLastError()));
            reset = false;
        }

        m_windowProperties.transparencySet = !reset;
    }
}
