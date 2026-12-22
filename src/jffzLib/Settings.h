#pragma once

#include <unordered_set>

#include <jffzLib/common/SettingsFolder.h>
#include <jffzLib/common/SettingsValues.h>

#include <jffzLib/SettingsConstants.h>

class SettingsObserver;
class FileWatcher;

enum struct OverlappingZonesAlgorithm : int
{
    Smallest = 0,
    Largest = 1,
    Positional = 2,
    ClosestCenter = 3,
    EnumElements = 4, // number of elements in the enum, not counting this
};

// The defaults here and in src\settings\SettingsViewModel.cs have to match.
struct Settings
{
    bool shiftDrag = true;
    bool mouseSwitch = false;
    bool mouseMiddleClickSpanningMultipleZones = false;
    bool displayOrWorkAreaChange_moveWindows = true;
    bool zoneSetChange_flashZones = false;
    bool zoneSetChange_moveWindows = false;
    bool overrideSnapHotkeys = false;
    bool moveWindowAcrossMonitors = false;
    bool moveWindowsBasedOnPosition = false;
    bool appLastZone_moveWindows = false;
    bool openWindowOnActiveMonitor = false;
    bool restoreSize = false;
    bool quickLayoutSwitch = true;
    int quickLayoutSwitchModifiers = 7; // bit flags: 1 = Win, 2 = Ctrl, 4 = Alt; always non-zero
    bool flashZonesOnQuickSwitch = true;
    bool use_cursorpos_editor_startupscreen = true;
    bool showZonesOnAllMonitors = false;
    bool spanZonesAcrossMonitors = false;
    bool makeDraggedWindowTransparent = false;
    bool systemTheme = true;
    bool showZoneNumber = true;
    bool allowSnapChildWindows = false;
    bool disableRoundCorners = false;
    std::wstring zoneColor = L"#F5FCFF";
    std::wstring zoneBorderColor = L"#FFFFFF";
    std::wstring zoneHighlightColor = L"#0078D7";
    std::wstring zoneNumberColor = L"#000000";
    int zoneHighlightOpacity = 50;
    OverlappingZonesAlgorithm overlappingZonesAlgorithm = OverlappingZonesAlgorithm::Smallest;
    Hotkey editorHotkey = Hotkey::from_settings(true, false, false, true, VK_OEM_3);
    bool windowSwitching = true;
    Hotkey nextTabHotkey = Hotkey::from_settings(true, false, false, false, VK_NEXT);
    Hotkey prevTabHotkey = Hotkey::from_settings(true, false, false, false, VK_PRIOR);
    bool monitorRotation = false;
    Hotkey monitorRotationHotkey = Hotkey::from_settings(false, false, true, false, 'X');
    bool layoutCycling = false;
    bool layoutCyclingFavoritesOnly = false;
    Hotkey nextLayoutHotkey = Hotkey::from_settings(true, true, true, false, VK_NEXT);
    Hotkey prevLayoutHotkey = Hotkey::from_settings(true, true, true, false, VK_PRIOR);
    bool zoneMoving = false;
    bool zoneMovingAcrossMonitors = false;
    Hotkey nextZoneHotkey = Hotkey::from_settings(true, true, true, false, VK_OEM_PERIOD);
    Hotkey prevZoneHotkey = Hotkey::from_settings(true, true, true, false, VK_OEM_COMMA);
    std::wstring excludedApps = L"";
    std::vector<std::wstring> excludedAppsArray;
};

class jffzSettings
{
public:
    static jffzSettings& instance();
    static inline const Settings& settings()
    {
        return instance().m_settings;
    }

    inline static std::wstring GetSettingsFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\settings.json";
    }

    // For tests.
    void SetSettings(const Settings& settings) { m_settings = settings; }

    void AddObserver(SettingsObserver& observer);
    void RemoveObserver(SettingsObserver& observer);

    void LoadSettings();

private:
    jffzSettings();
    ~jffzSettings() = default;

    Settings m_settings;
    std::unique_ptr<FileWatcher> m_settingsFileWatcher;
    std::unordered_set<SettingsObserver*> m_observers;

    template<typename T>
    void Update(std::optional<T> saved, SettingId id, T& setting);

    void NotifyObservers(SettingId id) const;
};
