using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text.Json;
using jffz.Common;

namespace jffz.Settings;

/// <summary>Opens the window where it was closed.</summary>
internal static partial class WindowPlacement
{
    private const int ShowNormal = 1;
    private const int ShowMaximized = 3;

    private static readonly string FileName = Path.Combine(SettingsFolder.Root, "settings-placement.json");

    public static void Restore(nint window)
    {
        try
        {
            var placement = JsonSerializer.Deserialize<Placement>(File.ReadAllText(FileName));
            placement.Length = Marshal.SizeOf<Placement>();
            placement.Flags = 0;
            placement.ShowCmd = placement.ShowCmd == ShowMaximized ? ShowMaximized : ShowNormal;
            SetWindowPlacement(window, placement);
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException or JsonException)
        {
            // Never closed before, so Windows picks the place.
        }
    }

    public static void Save(nint window)
    {
        var placement = new Placement { Length = Marshal.SizeOf<Placement>() };
        GetWindowPlacement(window, ref placement);
        try
        {
            File.WriteAllText(FileName, JsonSerializer.Serialize(placement));
        }
        catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
        {
            Logger.Warn($"Can't save the window position: {ex.Message}");
        }
    }

    [LibraryImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool SetWindowPlacement(nint window, in Placement placement);

    [LibraryImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool GetWindowPlacement(nint window, ref Placement placement);

    private struct Point
    {
        public int X { get; set; }

        public int Y { get; set; }
    }

    private struct Rect
    {
        public int Left { get; set; }

        public int Top { get; set; }

        public int Right { get; set; }

        public int Bottom { get; set; }
    }

    // WINDOWPLACEMENT, in this order.
    private struct Placement
    {
        public int Length { get; set; }

        public int Flags { get; set; }

        public int ShowCmd { get; set; }

        public Point MinPosition { get; set; }

        public Point MaxPosition { get; set; }

        public Rect NormalPosition { get; set; }
    }
}
