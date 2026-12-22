#pragma once

#include <guiddef.h>
#include <map>
#include <memory>
#include <optional>

#include <jffzLib/data/LayoutData.h>
#include <jffzLib/DataTypes.h>
#include <jffzLib/GuidUtils.h>

#include <jffzLib/common/FileWatcher.h>
#include <jffzLib/common/SettingsFolder.h>

namespace NonLocalizable
{
    namespace CustomLayoutsIds
    {
        const static wchar_t* CustomLayoutsArrayID = L"custom-layouts";
        const static wchar_t* UuidID = L"uuid";
        const static wchar_t* NameID = L"name";
        const static wchar_t* InfoID = L"info";
        const static wchar_t* TypeID = L"type";
        const static wchar_t* CanvasID = L"canvas";
        const static wchar_t* GridID = L"grid";
        const static wchar_t* SensitivityRadiusID = L"sensitivity-radius";

        // canvas
        const static wchar_t* RefHeightID = L"ref-height";
        const static wchar_t* RefWidthID = L"ref-width";
        const static wchar_t* ZonesID = L"zones";
        const static wchar_t* XAxisID = L"X";
        const static wchar_t* YAxisID = L"Y";
        const static wchar_t* WidthID = L"width";
        const static wchar_t* HeightID = L"height";

        // grid
        const static wchar_t* RowsID = L"rows";
        const static wchar_t* ColumnsID = L"columns";
        const static wchar_t* RowsPercentageID = L"rows-percentage";
        const static wchar_t* ColumnsPercentageID = L"columns-percentage";
        const static wchar_t* CellChildMapID = L"cell-child-map";
        const static wchar_t* ShowSpacingID = L"show-spacing";
        const static wchar_t* SpacingID = L"spacing";
    }
}

class CustomLayouts
{
public:
    using TCustomLayoutMap = std::unordered_map<GUID, jffzDataTypes::CustomLayoutData>;

    static CustomLayouts& instance();

    inline static std::wstring CustomLayoutsFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\custom-layouts.json";
    }

    void LoadData();

    std::optional<LayoutData> GetLayout(const GUID& id) const noexcept;
    std::optional<jffzDataTypes::CustomLayoutData> GetCustomLayoutData(const GUID& id) const noexcept;
    const TCustomLayoutMap& GetAllLayouts() const noexcept;
    const std::vector<GUID>& GetLayoutOrder() const noexcept;

private:
    CustomLayouts();
    ~CustomLayouts() = default;

    TCustomLayoutMap m_layouts;
    std::vector<GUID> m_order;
    std::unique_ptr<FileWatcher> m_fileWatcher;
};
