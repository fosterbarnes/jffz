using System.Collections.Generic;
using System.Text.Json;
using System.Text.Json.Serialization;

using static jffz.Editor.Data.CustomLayouts;

namespace jffz.Editor.Data
{
    public class CustomLayouts : EditorData<CustomLayoutListWrapper>
    {
        public string File
        {
            get
            {
                return LayoutFiles.CustomLayouts;
            }
        }

        public sealed class CanvasInfoWrapper
        {
            public struct CanvasZoneWrapper
            {
                [JsonPropertyName("X")]
                public int X { get; set; }

                [JsonPropertyName("Y")]
                public int Y { get; set; }

                public int Width { get; set; }

                public int Height { get; set; }
            }

            public int RefWidth { get; set; }

            public int RefHeight { get; set; }

            public List<CanvasZoneWrapper> Zones { get; set; }

            public int SensitivityRadius { get; set; } = LayoutDefaultSettings.DefaultSensitivityRadius;
        }

        public sealed class GridInfoWrapper
        {
            public int Rows { get; set; }

            public int Columns { get; set; }

            public List<int> RowsPercentage { get; set; }

            public List<int> ColumnsPercentage { get; set; }

            public int[][] CellChildMap { get; set; }

            public bool ShowSpacing { get; set; } = LayoutDefaultSettings.DefaultShowSpacing;

            public int Spacing { get; set; } = LayoutDefaultSettings.DefaultSpacing;

            public int SensitivityRadius { get; set; } = LayoutDefaultSettings.DefaultSensitivityRadius;
        }

        public struct CustomLayoutWrapper
        {
            public string Uuid { get; set; }

            public string Name { get; set; }

            public string Type { get; set; }

            public JsonElement Info { get; set; } // CanvasInfoWrapper or GridInfoWrapper
        }

        public struct CustomLayoutListWrapper
        {
            public List<CustomLayoutWrapper> CustomLayouts { get; set; }
        }

        public JsonElement ToJsonElement(CanvasInfoWrapper info)
        {
            string json = JsonSerializer.Serialize(info, LayoutJsonContext.Default.CanvasInfoWrapper);
            return JsonSerializer.Deserialize<JsonElement>(json);
        }

        public JsonElement ToJsonElement(GridInfoWrapper info)
        {
            string json = JsonSerializer.Serialize(info, LayoutJsonContext.Default.GridInfoWrapper);
            return JsonSerializer.Deserialize<JsonElement>(json);
        }

        public CanvasInfoWrapper CanvasFromJsonElement(string json)
        {
            return JsonSerializer.Deserialize(json, LayoutJsonContext.Default.CanvasInfoWrapper);
        }

        public GridInfoWrapper GridFromJsonElement(string json)
        {
            return JsonSerializer.Deserialize(json, LayoutJsonContext.Default.GridInfoWrapper);
        }
    }
}
