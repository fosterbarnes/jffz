using System;
using System.ComponentModel;
using System.IO;
using jffz.Common;
using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using WinRT.Interop;

namespace jffz.Settings;

public sealed partial class MainWindow : Window
{
    private const int MinimumSize = 480;

    private readonly nint _handle;

    public MainWindow()
    {
        Title = (Environment.IsPrivilegedProcess ? "Administrator: " : string.Empty) + Constants.AppName + " Settings";
        InitializeComponent();

        _handle = WindowNative.GetWindowHandle(this);
        ExtendsContentIntoTitleBar = true;
        SetTitleBar(AppTitleBar);
        AppWindow.SetIcon(Path.Combine(AppContext.BaseDirectory, @"Assets\icon.ico"));
        WindowPlacement.Restore(_handle);
        ApplyTheme();

        Settings.PropertyChanged += OnSettingChanged;
        Root.Loaded += (_, _) =>
        {
            ApplyMinimumSize();
            Root.XamlRoot.Changed += (_, _) => ApplyMinimumSize();
        };
        Closed += (_, _) => WindowPlacement.Save(_handle);
    }

    public SettingsViewModel Settings { get; } = new();

    private void OnSettingChanged(object? sender, PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(SettingsViewModel.ThemeIndex))
        {
            ApplyTheme();
        }
    }

    private void ApplyTheme()
    {
        Root.RequestedTheme = Settings.Theme;
        AppWindow.TitleBar.PreferredTheme = Settings.Theme switch
        {
            ElementTheme.Dark => TitleBarTheme.Dark,
            ElementTheme.Light => TitleBarTheme.Light,
            _ => TitleBarTheme.UseDefaultAppMode,
        };
    }

    // In real pixels, so it changes with the scaling of the monitor.
    private void ApplyMinimumSize()
    {
        var presenter = (OverlappedPresenter)AppWindow.Presenter;
        presenter.PreferredMinimumWidth = presenter.PreferredMinimumHeight = (int)(MinimumSize * Root.XamlRoot.RasterizationScale);
    }
}
