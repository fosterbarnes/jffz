#pragma once

#include <jffzLib/data/LayoutData.h>

#include <jffzLib/common/FileWatcher.h>
#include <jffzLib/common/SettingsFolder.h>

namespace NonLocalizable
{
    namespace LayoutTemplatesIds
    {
        const static wchar_t* LayoutTemplatesArrayID = L"layout-templates";
        const static wchar_t* TypeID = L"type";
        const static wchar_t* ShowSpacingID = L"show-spacing";
        const static wchar_t* SpacingID = L"spacing";
        const static wchar_t* ZoneCountID = L"zone-count";
        const static wchar_t* SensitivityRadiusID = L"sensitivity-radius";
    }
}

class LayoutTemplates
{
public:
    static LayoutTemplates& instance();

    inline static std::wstring LayoutTemplatesFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\layout-templates.json";
    }

    void LoadData();

    std::optional<LayoutData> GetLayout(jffzDataTypes::ZoneSetLayoutType type) const noexcept;

private:
    LayoutTemplates();
    ~LayoutTemplates() = default;

    std::unique_ptr<FileWatcher> m_fileWatcher;
    std::vector<LayoutData> m_layouts;
};
