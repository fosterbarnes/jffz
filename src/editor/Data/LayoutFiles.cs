using System;
using System.IO;
using System.Threading;
using jffz.Common;

namespace jffz.Editor.Data
{
    /// <summary>The JSON files the editor and the engine share.</summary>
    public static class LayoutFiles
    {
        public static string AppliedLayouts => Path.Combine(SettingsFolder.Zones, "applied-layouts.json");

        public static string CustomLayouts => Path.Combine(SettingsFolder.Zones, "custom-layouts.json");

        public static string LayoutTemplates => Path.Combine(SettingsFolder.Zones, "layout-templates.json");

        public static string LayoutHotkeys => Path.Combine(SettingsFolder.Zones, "layout-hotkeys.json");

        public static string EditorParameters => Path.Combine(SettingsFolder.Zones, "editor-parameters.json");

        public static string DefaultLayouts => Path.Combine(SettingsFolder.Zones, "default-layouts.json");

        public static string Read(string file)
        {
            // The engine may be writing the file right now.
            for (var attempt = 1; ; attempt++)
            {
                try
                {
                    return File.ReadAllText(file);
                }
                catch (IOException ex) when (ex is not FileNotFoundException && attempt < 10)
                {
                    Thread.Sleep(10);
                }
            }
        }
    }
}
