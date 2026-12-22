using System.Collections.Generic;

using static jffz.Editor.Data.LayoutTemplates;

namespace jffz.Editor.Data
{
    public class LayoutTemplates : EditorData<TemplateLayoutsListWrapper>
    {
        public string File
        {
            get
            {
                return LayoutFiles.LayoutTemplates;
            }
        }

        public struct TemplateLayoutWrapper
        {
            public string Type { get; set; }

            public bool ShowSpacing { get; set; }

            public int Spacing { get; set; }

            public int ZoneCount { get; set; }

            public int SensitivityRadius { get; set; }
        }

        public struct TemplateLayoutsListWrapper
        {
            public List<TemplateLayoutWrapper> LayoutTemplates { get; set; }
        }
    }
}
