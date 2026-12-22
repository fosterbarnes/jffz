using System;
using jffz.Common;
using Microsoft.UI.Xaml;

namespace jffz.Settings;

/// <summary>Started by the tray app as "jffz.Settings.exe [process ID of the tray app]", and closes together with it.</summary>
public sealed partial class App : Application
{
    private MainWindow? _window;

    public App()
    {
        Logger.Init("jffz.Settings");
        UnhandledException += (_, e) => Logger.Error("Unhandled exception", e.Exception);
        InitializeComponent();
    }

    protected override void OnLaunched(LaunchActivatedEventArgs args)
    {
        var window = _window = new MainWindow();
        window.Activate();

        if (Environment.GetCommandLineArgs() is [_, var id, ..] && int.TryParse(id, out var trayApp))
        {
            ParentProcess.OnExit(trayApp, () => window.DispatcherQueue.TryEnqueue(window.Close));
        }
    }
}
