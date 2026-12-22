#pragma once

#include <jffzLib/Zone.h>
#include <jffzLib/util.h>

// Mapping zone id to zone
using ZonesMap = std::map<ZoneIndex, Zone>;

namespace jffzDataTypes
{
    struct CustomLayoutData;
}

class LayoutConfigurator
{
public:
    static ZonesMap Focus(jffzUtils::Rect workArea, int zoneCount) noexcept;
    static ZonesMap Rows(jffzUtils::Rect workArea, int zoneCount, int spacing) noexcept;
    static ZonesMap Columns(jffzUtils::Rect workArea, int zoneCount, int spacing) noexcept;
    static ZonesMap Grid(jffzUtils::Rect workArea, int zoneCount, int spacing) noexcept;
    static ZonesMap PriorityGrid(jffzUtils::Rect workArea, int zoneCount, int spacing) noexcept;
    static ZonesMap Custom(jffzUtils::Rect workArea, HMONITOR monitor, const jffzDataTypes::CustomLayoutData& data, int spacing) noexcept;
};
