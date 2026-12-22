using System.Collections.Generic;

using static jffz.Editor.Data.DefaultLayouts;

namespace jffz.Editor.Data
{
    public class DefaultLayouts : EditorData<DefaultLayoutsListWrapper>
    {
        public string File
        {
            get
            {
                return LayoutFiles.DefaultLayouts;
            }
        }

        public struct DefaultLayoutWrapper
        {
            public struct LayoutWrapper
            {
                public string Uuid { get; set; }

                public string Type { get; set; }

                public bool ShowSpacing { get; set; }

                public int Spacing { get; set; }

                public int ZoneCount { get; set; }

                public int SensitivityRadius { get; set; }
            }

            public string MonitorConfiguration { get; set; }

            public LayoutWrapper Layout { get; set; }
        }

        public struct DefaultLayoutsListWrapper
        {
            public List<DefaultLayoutWrapper> DefaultLayouts { get; set; }
        }
    }
}
