using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.UI;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Media.Imaging;
using Windows.UI;

namespace jffz.Settings.Controls;

/// <summary>Three zones on the user's wallpaper, in the colors from the settings.</summary>
public sealed partial class ZonePreview : UserControl
{
    private const uint GetDesktopWallpaper = 0x73;

    private SettingsViewModel _settings = null!;

    public ZonePreview()
    {
        InitializeComponent();

        if (WallpaperPath() is { } path && File.Exists(path))
        {
            Wallpaper.Source = new BitmapImage(new Uri(path));
        }

        Loaded += (_, _) => Screen.Opacity = IsEnabled ? 1 : 0.4;
        IsEnabledChanged += (_, _) => Screen.Opacity = IsEnabled ? 1 : 0.4;
    }

    public SettingsViewModel Settings
    {
        get => _settings;
        set
        {
            _settings = value;
            _settings.PropertyChanged += (_, _) => Update();
            Update();
        }
    }

    private static unsafe string? WallpaperPath()
    {
        var path = stackalloc char[260];
        return SystemParametersInfoW(GetDesktopWallpaper, 260, path, 0) ? new string(path) : null;
    }

    private void Update()
    {
        var settings = _settings;
        var custom = settings.HasCustomColors;
        var accent = ((SolidColorBrush)Resources["WindowsAccentBrush"]).Color;

        // "Windows default" is shown the way it looks with dark apps.
        Zone1.Background = Fill(custom ? settings.ZoneHighlightColor : accent);
        Zone2.Background = Zone3.Background = Fill(custom ? settings.ZoneInactiveColor : Colors.Black);
        Zone1.BorderBrush = Zone2.BorderBrush = Zone3.BorderBrush = new SolidColorBrush(custom ? settings.ZoneBorderColor : accent);
        Number1.Foreground = Number2.Foreground = Number3.Foreground = new SolidColorBrush(custom ? settings.ZoneNumberColor : Colors.White);
        Number1.Visibility = Number2.Visibility = Number3.Visibility = settings.ShowZoneNumber ? Visibility.Visible : Visibility.Collapsed;

        SolidColorBrush Fill(Color color) => new(color) { Opacity = settings.ZoneOpacity / 100.0 };
    }

    [LibraryImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static unsafe partial bool SystemParametersInfoW(uint action, uint size, char* value, uint flags);
}
