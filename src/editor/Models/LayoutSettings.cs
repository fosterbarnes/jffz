using jffz.Editor.Models;
using jffz.Editor.Data;

namespace jffz.Editor
{
    public class LayoutSettings
    {
        public string ZonesetUuid { get; set; } = string.Empty;

        public LayoutType Type { get; set; } = LayoutType.PriorityGrid;

        public bool ShowSpacing { get; set; } = LayoutDefaultSettings.DefaultShowSpacing;

        public int Spacing { get; set; } = LayoutDefaultSettings.DefaultSpacing;

        public int ZoneCount { get; set; } = LayoutDefaultSettings.DefaultZoneCount;

        public int SensitivityRadius { get; set; } = LayoutDefaultSettings.DefaultSensitivityRadius;
    }
}
