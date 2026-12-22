#pragma once

#include <jffzLib/DataTypes.h>

#include <jffzLib/common/SettingsFolder.h>

namespace NonLocalizable
{
    namespace AppZoneHistoryIds
    {
        const static wchar_t* AppZoneHistoryID = L"app-zone-history";
        const static wchar_t* AppPathID = L"app-path";
        const static wchar_t* HistoryID = L"history";
        const static wchar_t* LayoutIndexesID = L"zone-index-set";
        const static wchar_t* LayoutIdID = L"zoneset-uuid";
        const static wchar_t* DeviceIdID = L"device-id";
        const static wchar_t* DeviceID = L"device";
        const static wchar_t* MonitorID = L"monitor";
        const static wchar_t* MonitorInstanceID = L"monitor-instance";
        const static wchar_t* MonitorSerialNumberID = L"serial-number";
        const static wchar_t* MonitorNumberID = L"monitor-number";
        const static wchar_t* VirtualDesktopID = L"virtual-desktop";
    }
}

class AppZoneHistory
{
public:
    using TAppZoneHistoryMap = std::unordered_map<std::wstring, std::vector<jffzDataTypes::AppZoneHistoryData>>;

    static AppZoneHistory& instance();

    inline static std::wstring AppZoneHistoryFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\app-zone-history.json";
    }

    // For tests.
    void SetAppZoneHistory(const TAppZoneHistoryMap& history) { m_history = history; }

    void LoadData();
    void SaveData();
    void AdjustWorkAreaIds(const std::vector<jffzDataTypes::MonitorId>& ids);

    bool SetAppLastZones(HWND window, const jffzDataTypes::WorkAreaId& workAreaId, const GUID& layoutId, const ZoneIndexSet& zoneIndexSet);
    bool RemoveAppLastZone(HWND window, const jffzDataTypes::WorkAreaId& workAreaId, const GUID& layoutId);

    void RemoveApp(const std::wstring& appPath);

    const TAppZoneHistoryMap& GetFullAppZoneHistory() const noexcept;
    std::optional<jffzDataTypes::AppZoneHistoryData> GetZoneHistory(const std::wstring& appPath, const jffzDataTypes::WorkAreaId& workAreaId) const noexcept;

    bool IsAnotherWindowOfApplicationInstanceZoned(HWND window, const jffzDataTypes::WorkAreaId& workAreaId) const noexcept;
    ZoneIndexSet GetAppLastZoneIndexSet(HWND window, const jffzDataTypes::WorkAreaId& workAreaId, const GUID& layoutId) const;

    void SyncVirtualDesktops(const GUID& currentVirtualDesktop, const GUID& lastUsedVirtualDesktop, std::optional<std::vector<GUID>> desktops);

private:
    AppZoneHistory();
    ~AppZoneHistory() = default;

    TAppZoneHistoryMap m_history;
};
