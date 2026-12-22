#pragma once

#include <jffzLib/data/LayoutData.h>
#include <jffzLib/common/FileWatcher.h>
#include <jffzLib/common/SettingsFolder.h>

namespace NonLocalizable
{
    namespace DefaultLayoutsIds
    {
        const static wchar_t* DefaultLayoutsArrayID = L"default-layouts";
        const static wchar_t* MonitorConfigurationTypeID = L"monitor-configuration";
        const static wchar_t* LayoutID = L"layout";
        const static wchar_t* UuidID = L"uuid";
        const static wchar_t* TypeID = L"type";
        const static wchar_t* ShowSpacingID = L"show-spacing";
        const static wchar_t* SpacingID = L"spacing";
        const static wchar_t* ZoneCountID = L"zone-count";
        const static wchar_t* SensitivityRadiusID = L"sensitivity-radius";
    }
}

enum class MonitorConfigurationType
{
    Horizontal = 0,
    Vertical
};

class DefaultLayouts
{
public:
    using TDefaultLayoutsContainer = std::map<MonitorConfigurationType, LayoutData>;

    static DefaultLayouts& instance();

    inline static std::wstring DefaultLayoutsFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\default-layouts.json";
    }

    void LoadData();

    LayoutData GetDefaultLayout(MonitorConfigurationType type = MonitorConfigurationType::Horizontal) const noexcept;

private:
    DefaultLayouts();
    ~DefaultLayouts() = default;

    TDefaultLayoutsContainer m_layouts;
    std::unique_ptr<FileWatcher> m_fileWatcher;
};
