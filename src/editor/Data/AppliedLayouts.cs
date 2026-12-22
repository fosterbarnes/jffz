using System.Collections.Generic;

namespace jffz.Editor.Data
{
    public class AppliedLayouts : EditorData<AppliedLayouts.AppliedLayoutsListWrapper>
    {
        public string File
        {
            get
            {
                return LayoutFiles.AppliedLayouts;
            }
        }

        public struct AppliedLayoutWrapper
        {
            public struct DeviceIdWrapper
            {
                public string Monitor { get; set; }

                public string MonitorInstance { get; set; }

                public int MonitorNumber { get; set; }

                public string SerialNumber { get; set; }

                public string VirtualDesktop { get; set; }
            }

            public struct LayoutWrapper
            {
                public string Uuid { get; set; }

                public string Type { get; set; }

                public bool ShowSpacing { get; set; }

                public int Spacing { get; set; }

                public int ZoneCount { get; set; }

                public int SensitivityRadius { get; set; }
            }

            public DeviceIdWrapper Device { get; set; }

            public LayoutWrapper AppliedLayout { get; set; }
        }

        public struct AppliedLayoutsListWrapper
        {
            public List<AppliedLayoutWrapper> AppliedLayouts { get; set; }
        }
    }
}
