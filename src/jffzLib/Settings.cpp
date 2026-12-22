#include "pch.h"
#include "Settings.h"

#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>
#include <jffzLib/common/FileWatcher.h>
#include <jffzLib/common/string_utils.h>

#include <jffzLib/WinHookEventIDs.h>
#include <jffzLib/SettingsObserver.h>

namespace NonLocalizable
{
    const wchar_t ShiftDragID[] = L"jffz_shiftDrag";
    const wchar_t MouseSwitchID[] = L"jffz_mouseSwitch";
    const wchar_t MouseMiddleClickSpanningMultipleZonesID[] = L"jffz_mouseMiddleClickSpanningMultipleZones";
    const wchar_t OverrideSnapHotKeysID[] = L"jffz_overrideSnapHotkeys";
    const wchar_t MoveWindowAcrossMonitorsID[] = L"jffz_moveWindowAcrossMonitors";
    const wchar_t MoveWindowsBasedOnPositionID[] = L"jffz_moveWindowsBasedOnPosition";
    const wchar_t OverlappingZonesAlgorithmID[] = L"jffz_overlappingZonesAlgorithm";
    const wchar_t DisplayOrWorkAreaChangeMoveWindowsID[] = L"jffz_displayOrWorkAreaChange_moveWindows";
    const wchar_t ZoneSetChangeMoveWindowsID[] = L"jffz_zoneSetChange_moveWindows";
    const wchar_t AppLastZoneMoveWindowsID[] = L"jffz_appLastZone_moveWindows";
    const wchar_t OpenWindowOnActiveMonitorID[] = L"jffz_openWindowOnActiveMonitor";
    const wchar_t RestoreSizeID[] = L"jffz_restoreSize";
    const wchar_t QuickLayoutSwitch[] = L"jffz_quickLayoutSwitch";
    const wchar_t QuickLayoutSwitchModifiersID[] = L"jffz_quickLayoutSwitchModifiers";
    const wchar_t FlashZonesOnQuickSwitch[] = L"jffz_flashZonesOnQuickSwitch";
    const wchar_t UseCursorPosEditorStartupScreenID[] = L"use_cursorpos_editor_startupscreen";
    const wchar_t ShowOnAllMonitorsID[] = L"jffz_show_on_all_monitors";
    const wchar_t SpanZonesAcrossMonitorsID[] = L"jffz_span_zones_across_monitors";
    const wchar_t MakeDraggedWindowTransparentID[] = L"jffz_makeDraggedWindowTransparent";
    const wchar_t AllowChildWindowSnapID[] = L"jffz_allowChildWindowSnap";
    const wchar_t DisableRoundCornersOnSnapping[] = L"jffz_disableRoundCornersOnSnap";

    const wchar_t SystemThemeID[] = L"jffz_systemTheme";
    const wchar_t ZoneColorID[] = L"jffz_zoneColor";
    const wchar_t ZoneBorderColorID[] = L"jffz_zoneBorderColor";
    const wchar_t ZoneHighlightColorID[] = L"jffz_zoneHighlightColor";
    const wchar_t ZoneNumberColorID[] = L"jffz_zoneNumberColor";
    const wchar_t EditorHotkeyID[] = L"jffz_editor_hotkey";
    const wchar_t WindowSwitchingToggleID[] = L"jffz_windowSwitching";
    const wchar_t NextTabHotkeyID[] = L"jffz_nextTab_hotkey";
    const wchar_t PrevTabHotkeyID[] = L"jffz_prevTab_hotkey";
    const wchar_t MonitorRotationID[] = L"jffz_monitorRotation";
    const wchar_t MonitorRotationHotkeyID[] = L"jffz_monitorRotation_hotkey";
    const wchar_t LayoutCyclingID[] = L"jffz_layoutCycling";
    const wchar_t LayoutCyclingFavoritesOnlyID[] = L"jffz_layoutCyclingFavoritesOnly";
    const wchar_t NextLayoutHotkeyID[] = L"jffz_nextLayout_hotkey";
    const wchar_t PrevLayoutHotkeyID[] = L"jffz_prevLayout_hotkey";
    const wchar_t ZoneMovingID[] = L"jffz_zoneMoving";
    const wchar_t ZoneMovingAcrossMonitorsID[] = L"jffz_zoneMovingAcrossMonitors";
    const wchar_t NextZoneHotkeyID[] = L"jffz_nextZone_hotkey";
    const wchar_t PrevZoneHotkeyID[] = L"jffz_prevZone_hotkey";
    const wchar_t ExcludedAppsID[] = L"jffz_excluded_apps";
    const wchar_t ZoneHighlightOpacityID[] = L"jffz_highlight_opacity";
    const wchar_t ShowZoneNumberID[] = L"jffz_showZoneNumber";
}

jffzSettings::jffzSettings()
{
    const std::wstring& settingsFileName = GetSettingsFileName();
    m_settingsFileWatcher = std::make_unique<FileWatcher>(settingsFileName, [&]() {
        PostMessageW(HWND_BROADCAST, WM_PRIV_SETTINGS_CHANGED, NULL, NULL);
    });
}

jffzSettings& jffzSettings::instance()
{
    static jffzSettings instance;
    return instance;
}

void jffzSettings::AddObserver(SettingsObserver& observer)
{
    m_observers.insert(&observer);
}

void jffzSettings::RemoveObserver(SettingsObserver& observer)
{
    auto iter = m_observers.find(&observer);
    if (iter != m_observers.end())
    {
        m_observers.erase(iter);
    }
}

template<typename T>
void jffzSettings::Update(std::optional<T> saved, SettingId id, T& setting)
{
    if (saved && *saved != setting)
    {
        setting = std::move(*saved);
        NotifyObservers(id);
    }
}

void jffzSettings::LoadSettings()
{
    try
    {
        auto jsonOpt = json::from_file(GetSettingsFileName());
        if (!jsonOpt)
        {
            Logger::warn(L"Failed to read from settings file");
            return;
        }

        const SettingsValues values(*jsonOpt);

        // flags
        Update(values.get_bool_value(NonLocalizable::ShiftDragID), SettingId::ShiftDrag, m_settings.shiftDrag);
        Update(values.get_bool_value(NonLocalizable::MouseSwitchID), SettingId::MouseSwitch, m_settings.mouseSwitch);
        Update(values.get_bool_value(NonLocalizable::MouseMiddleClickSpanningMultipleZonesID), SettingId::MouseMiddleClickSpanningMultipleZones, m_settings.mouseMiddleClickSpanningMultipleZones);
        Update(values.get_bool_value(NonLocalizable::OverrideSnapHotKeysID), SettingId::OverrideSnapHotkeys, m_settings.overrideSnapHotkeys);
        Update(values.get_bool_value(NonLocalizable::MoveWindowAcrossMonitorsID), SettingId::MoveWindowAcrossMonitors, m_settings.moveWindowAcrossMonitors);
        Update(values.get_bool_value(NonLocalizable::MoveWindowsBasedOnPositionID), SettingId::MoveWindowsBasedOnPosition, m_settings.moveWindowsBasedOnPosition);
        Update(values.get_bool_value(NonLocalizable::DisplayOrWorkAreaChangeMoveWindowsID), SettingId::DisplayOrWorkAreaChangeMoveWindows, m_settings.displayOrWorkAreaChange_moveWindows);
        Update(values.get_bool_value(NonLocalizable::ZoneSetChangeMoveWindowsID), SettingId::ZoneSetChangeMoveWindows, m_settings.zoneSetChange_moveWindows);
        Update(values.get_bool_value(NonLocalizable::AppLastZoneMoveWindowsID), SettingId::AppLastZoneMoveWindows, m_settings.appLastZone_moveWindows);
        Update(values.get_bool_value(NonLocalizable::OpenWindowOnActiveMonitorID), SettingId::OpenWindowOnActiveMonitor, m_settings.openWindowOnActiveMonitor);
        Update(values.get_bool_value(NonLocalizable::RestoreSizeID), SettingId::RestoreWindowSize, m_settings.restoreSize);
        Update(values.get_bool_value(NonLocalizable::QuickLayoutSwitch), SettingId::QuickLayoutSwitch, m_settings.quickLayoutSwitch);
        Update(values.get_bool_value(NonLocalizable::FlashZonesOnQuickSwitch), SettingId::FlashZonesOnQuickSwitch, m_settings.flashZonesOnQuickSwitch);
        Update(values.get_bool_value(NonLocalizable::UseCursorPosEditorStartupScreenID), SettingId::LaunchEditorOnScreenWhereCursorPlaced, m_settings.use_cursorpos_editor_startupscreen);
        Update(values.get_bool_value(NonLocalizable::ShowOnAllMonitorsID), SettingId::ShowOnAllMonitors, m_settings.showZonesOnAllMonitors);
        Update(values.get_bool_value(NonLocalizable::SpanZonesAcrossMonitorsID), SettingId::SpanZonesAcrossMonitors, m_settings.spanZonesAcrossMonitors);
        Update(values.get_bool_value(NonLocalizable::MakeDraggedWindowTransparentID), SettingId::MakeDraggedWindowsTransparent, m_settings.makeDraggedWindowTransparent);
        Update(values.get_bool_value(NonLocalizable::WindowSwitchingToggleID), SettingId::WindowSwitching, m_settings.windowSwitching);
        Update(values.get_bool_value(NonLocalizable::MonitorRotationID), SettingId::MonitorRotation, m_settings.monitorRotation);
        Update(values.get_bool_value(NonLocalizable::LayoutCyclingID), SettingId::LayoutCycling, m_settings.layoutCycling);
        Update(values.get_bool_value(NonLocalizable::LayoutCyclingFavoritesOnlyID), SettingId::LayoutCyclingFavoritesOnly, m_settings.layoutCyclingFavoritesOnly);
        Update(values.get_bool_value(NonLocalizable::ZoneMovingID), SettingId::ZoneMoving, m_settings.zoneMoving);
        Update(values.get_bool_value(NonLocalizable::ZoneMovingAcrossMonitorsID), SettingId::ZoneMovingAcrossMonitors, m_settings.zoneMovingAcrossMonitors);
        Update(values.get_bool_value(NonLocalizable::SystemThemeID), SettingId::SystemTheme, m_settings.systemTheme);
        Update(values.get_bool_value(NonLocalizable::ShowZoneNumberID), SettingId::ShowZoneNumber, m_settings.showZoneNumber);
        Update(values.get_bool_value(NonLocalizable::AllowChildWindowSnapID), SettingId::AllowSnapChildWindows, m_settings.allowSnapChildWindows);
        Update(values.get_bool_value(NonLocalizable::DisableRoundCornersOnSnapping), SettingId::DisableRoundCornersOnSnapping, m_settings.disableRoundCorners);

        // Zero would make bare number keys switch layouts, so only 1..7 (Win, Ctrl, Alt combinations) is accepted.
        if (auto val = values.get_int_value(NonLocalizable::QuickLayoutSwitchModifiersID))
        {
            if (*val >= 1 && *val <= 7)
            {
                m_settings.quickLayoutSwitchModifiers = *val;
            }
        }

        // colors
        Update(values.get_string_value(NonLocalizable::ZoneColorID), SettingId::ZoneColor, m_settings.zoneColor);
        Update(values.get_string_value(NonLocalizable::ZoneBorderColorID), SettingId::ZoneBorderColor, m_settings.zoneBorderColor);
        Update(values.get_string_value(NonLocalizable::ZoneHighlightColorID), SettingId::ZoneHighlightColor, m_settings.zoneHighlightColor);
        Update(values.get_string_value(NonLocalizable::ZoneNumberColorID), SettingId::ZoneNumberColor, m_settings.zoneNumberColor);
        Update(values.get_int_value(NonLocalizable::ZoneHighlightOpacityID), SettingId::ZoneHighlightOpacity, m_settings.zoneHighlightOpacity);

        // hotkeys
        Update(values.get_hotkey_value(NonLocalizable::EditorHotkeyID), SettingId::EditorHotkey, m_settings.editorHotkey);
        Update(values.get_hotkey_value(NonLocalizable::NextTabHotkeyID), SettingId::NextTabHotkey, m_settings.nextTabHotkey);
        Update(values.get_hotkey_value(NonLocalizable::PrevTabHotkeyID), SettingId::PrevTabHotkey, m_settings.prevTabHotkey);
        Update(values.get_hotkey_value(NonLocalizable::MonitorRotationHotkeyID), SettingId::MonitorRotationHotkey, m_settings.monitorRotationHotkey);
        Update(values.get_hotkey_value(NonLocalizable::NextLayoutHotkeyID), SettingId::NextLayoutHotkey, m_settings.nextLayoutHotkey);
        Update(values.get_hotkey_value(NonLocalizable::PrevLayoutHotkeyID), SettingId::PrevLayoutHotkey, m_settings.prevLayoutHotkey);
        Update(values.get_hotkey_value(NonLocalizable::NextZoneHotkeyID), SettingId::NextZoneHotkey, m_settings.nextZoneHotkey);
        Update(values.get_hotkey_value(NonLocalizable::PrevZoneHotkeyID), SettingId::PrevZoneHotkey, m_settings.prevZoneHotkey);

        // excluded apps
        if (auto val = values.get_string_value(NonLocalizable::ExcludedAppsID))
        {
            std::wstring apps = std::move(*val);
            std::vector<std::wstring> excludedApps;
            auto excludedUppercase = apps;
            CharUpperBuffW(excludedUppercase.data(), static_cast<DWORD>(excludedUppercase.length()));
            std::wstring_view view(excludedUppercase);
            view = left_trim<wchar_t>(trim<wchar_t>(view));

            while (!view.empty())
            {
                auto pos = (std::min)(view.find_first_of(L"\r\n"), view.length());
                excludedApps.emplace_back(view.substr(0, pos));
                view.remove_prefix(pos);
                view = left_trim<wchar_t>(trim<wchar_t>(view));
            }

            if (m_settings.excludedAppsArray != excludedApps)
            {
                m_settings.excludedApps = apps;
                m_settings.excludedAppsArray = excludedApps;
                NotifyObservers(SettingId::ExcludedApps);
            }
        }

        // algorithms
        if (const auto val = values.get_int_value(NonLocalizable::OverlappingZonesAlgorithmID))
        {
            if (*val >= 0 && *val < static_cast<int>(OverlappingZonesAlgorithm::EnumElements))
            {
                Update(std::optional(static_cast<OverlappingZonesAlgorithm>(*val)), SettingId::OverlappingZonesAlgorithm, m_settings.overlappingZonesAlgorithm);
            }
        }
    }
    catch (const winrt::hresult_error& e)
    {
        // The app still works, with the settings it had before.
        Logger::error(L"Failed to read settings. {}", e.message());
        MessageBoxW(nullptr, L"Failed to load the settings. Default settings will be used.", Constants::AppName, MB_OK);
    }
}

void jffzSettings::NotifyObservers(SettingId id) const
{
    for (auto observer : m_observers)
    {
        if (observer->WantsToBeNotified(id))
        {
            observer->SettingsUpdate(id);
        }
    }
}
