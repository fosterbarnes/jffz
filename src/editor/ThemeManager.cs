using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Windows;
using ControlzEx.Theming;
using Microsoft.Win32;
using WindowsThemes = ControlzEx.Theming.ThemeManager;

namespace jffz.Editor
{
    /// <summary>Loads the colors in Themes\ that match what Windows uses: light, dark or a high contrast theme.</summary>
    public sealed class ThemeManager : IDisposable
    {
        private const string CurrentThemeKey = @"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes";

        private readonly Application _app;

        public ThemeManager(Application app)
        {
            _app = app;

            foreach (var file in new[] { "Light", "Dark", "HighContrast1", "HighContrast2", "HighContrastBlack", "HighContrastWhite" })
            {
                WindowsThemes.Current.AddLibraryTheme(new LibraryTheme(new Uri($"pack://application:,,,/Themes/{file}.xaml"), ThemeProvider.Instance));
            }

            Apply();
            WindowsThemes.Current.ThemeSyncMode = ThemeSyncMode.SyncWithAppMode;
            WindowsThemes.Current.ThemeChanged += OnThemeChanged;
            SystemParameters.StaticPropertyChanged += OnSystemParameterChanged;
        }

        public void Dispose()
        {
            WindowsThemes.Current.ThemeChanged -= OnThemeChanged;
            SystemParameters.StaticPropertyChanged -= OnSystemParameterChanged;
        }

        private static string ThemeName()
        {
            if (!WindowsThemeHelper.IsHighContrastEnabled())
            {
                return WindowsThemeHelper.GetWindowsBaseColor() + ".Accent1";
            }

            var themeFile = Registry.GetValue(CurrentThemeKey, "CurrentTheme", string.Empty) as string;
            return Path.GetFileNameWithoutExtension(themeFile) switch
            {
                "hc2" => "HighContrast.Accent3",
                "hcblack" => "HighContrast.Accent4",
                "hcwhite" => "HighContrast.Accent5",
                _ => "HighContrast.Accent2",
            };
        }

        private void Apply() => WindowsThemes.Current.ChangeTheme(_app, ThemeName());

        private void OnSystemParameterChanged(object sender, PropertyChangedEventArgs e)
        {
            if (e.PropertyName == nameof(SystemParameters.HighContrast))
            {
                Apply();
            }
        }

        private void OnThemeChanged(object sender, ThemeChangedEventArgs e)
        {
            // Changing the theme here raises the same event again.
            WindowsThemes.Current.ThemeChanged -= OnThemeChanged;
            try
            {
                Apply();
            }
            finally
            {
                WindowsThemes.Current.ThemeChanged += OnThemeChanged;
            }
        }

        private sealed class ThemeProvider : LibraryThemeProvider
        {
            public static readonly ThemeProvider Instance = new();

            private ThemeProvider()
                : base(true)
            {
            }

            public override void FillColorSchemeValues(Dictionary<string, string> values, RuntimeThemeColorValues colorValues)
            {
            }
        }
    }
}
