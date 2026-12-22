#pragma once

#include <guiddef.h>

#include <jffzLib/data/LayoutDefaults.h>
#include <jffzLib/DataTypes.h>

struct LayoutData
{
    GUID uuid = GUID_NULL;
    jffzDataTypes::ZoneSetLayoutType type = jffzDataTypes::ZoneSetLayoutType::PriorityGrid;
    bool showSpacing = DefaultValues::ShowSpacing;
    int spacing = DefaultValues::Spacing;
    int zoneCount = DefaultValues::ZoneCount;
    int sensitivityRadius = DefaultValues::SensitivityRadius;
};

inline bool operator==(const LayoutData& lhs, const LayoutData& rhs)
{
    return lhs.uuid == rhs.uuid &&
           lhs.type == rhs.type &&
           lhs.showSpacing == rhs.showSpacing &&
           lhs.spacing == rhs.spacing &&
           lhs.zoneCount == rhs.zoneCount &&
           lhs.sensitivityRadius == rhs.sensitivityRadius;
}
