using System;
using System.IO;

namespace jffz.Common;

/// <summary>Where everything the app saves lives. The C++ side has the same three folders in SettingsFolder.h.</summary>
public static class SettingsFolder
{
    /// <summary>Gets the folder with the app's own settings.json.</summary>
    public static string Root { get; } = Create(Path.Combine(Environment.GetEnvironmentVariable("LOCALAPPDATA") ?? string.Empty, Constants.AppName));

    /// <summary>Gets the folder with the engine's settings.json, layouts and window history.</summary>
    public static string Zones { get; } = Create(Path.Combine(Root, "jffz"));

    public static string Logs { get; } = Create(Path.Combine(Root, "logs"));

    private static string Create(string path) => Directory.CreateDirectory(path).FullName;
}
