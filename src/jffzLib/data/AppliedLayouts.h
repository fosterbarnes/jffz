#pragma once

#include <map>
#include <memory>
#include <optional>

#include <jffzLib/data/LayoutData.h>

#include <jffzLib/common/FileWatcher.h>
#include <jffzLib/common/SettingsFolder.h>

namespace NonLocalizable
{
    namespace AppliedLayoutsIds
    {
        const static wchar_t* AppliedLayoutsArrayID = L"applied-layouts";
        const static wchar_t* DeviceIdID = L"device-id";
        const static wchar_t* DeviceID = L"device";
        const static wchar_t* MonitorID = L"monitor";
        const static wchar_t* MonitorInstanceID = L"monitor-instance";
        const static wchar_t* MonitorSerialNumberID = L"serial-number";
        const static wchar_t* MonitorNumberID = L"monitor-number";
        const static wchar_t* VirtualDesktopID = L"virtual-desktop";
        const static wchar_t* AppliedLayoutID = L"applied-layout";
        const static wchar_t* UuidID = L"uuid";
        const static wchar_t* TypeID = L"type";
        const static wchar_t* ShowSpacingID = L"show-spacing";
        const static wchar_t* SpacingID = L"spacing";
        const static wchar_t* ZoneCountID = L"zone-count";
        const static wchar_t* SensitivityRadiusID = L"sensitivity-radius";
    }
}

class AppliedLayouts
{
public:
    using TAppliedLayoutsMap = std::unordered_map<jffzDataTypes::WorkAreaId, LayoutData>;

    static AppliedLayouts& instance();

    inline static std::wstring AppliedLayoutsFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\applied-layouts.json";
    }

    // For tests.
    void SetAppliedLayouts(const TAppliedLayoutsMap& layouts) { m_layouts = layouts; }

    void LoadData();
    void SaveData();
    void AdjustWorkAreaIds(const std::vector<jffzDataTypes::MonitorId>& ids);

    void SyncVirtualDesktops(const GUID& currentVirtualDesktop, const GUID& lastUsedVirtualDesktop, std::optional<std::vector<GUID>> desktops);

    std::optional<LayoutData> GetDeviceLayout(const jffzDataTypes::WorkAreaId& id) const noexcept;
    const TAppliedLayoutsMap& GetAppliedLayoutMap() const noexcept;

    bool IsLayoutApplied(const jffzDataTypes::WorkAreaId& id) const noexcept;

    bool ApplyLayout(const jffzDataTypes::WorkAreaId& deviceId, LayoutData layout);
    bool ApplyDefaultLayout(const jffzDataTypes::WorkAreaId& deviceId);
    bool CloneLayout(const jffzDataTypes::WorkAreaId& srcId, const jffzDataTypes::WorkAreaId& dstId);

private:
    AppliedLayouts();
    ~AppliedLayouts() = default;

    std::unique_ptr<FileWatcher> m_fileWatcher;
    TAppliedLayoutsMap m_layouts;
};
