using System;
using System.ComponentModel;
using System.Globalization;
using System.IO;
using System.Runtime.CompilerServices;
using System.Text.Json;
using System.Text.Json.Nodes;
using System.Threading;
using jffz.Common;
using Microsoft.UI.Xaml;
using Windows.UI;

namespace jffz.Settings;

/// <summary>
/// Every setting, with its name in the file and its default. The engine has the same names in
/// src\jffzLib\Settings.cpp and the same defaults in Settings.h, so change both sides together.
/// </summary>
public sealed partial class SettingsViewModel : INotifyPropertyChanged
{
    private const int Win = 1;
    private const int Ctrl = 2;
    private const int Alt = 4;

    private static readonly string[] Themes = ["dark", "light", "system"];

    private readonly SettingsFile _app = new(Path.Combine(SettingsFolder.Root, "settings.json"));
    private readonly SettingsFile _zones = new(Path.Combine(SettingsFolder.Zones, "settings.json"));

    public event PropertyChangedEventHandler? PropertyChanged;

    // The app
    public bool IsEnabled { get => GetApp("enabled", true); set => SetApp("enabled", IsEnabled, value); }

    public bool RunAtStartup { get => GetApp("startup", true); set => SetApp("startup", RunAtStartup, value); }

    public int ThemeIndex
    {
        get => Array.IndexOf(Themes, GetApp("theme", "system")) is >= 0 and var index ? index : Array.IndexOf(Themes, "system");
        set => SetApp("theme", Themes[ThemeIndex], Themes[value]);
    }

    public ElementTheme Theme => Themes[ThemeIndex] switch
    {
        "dark" => ElementTheme.Dark,
        "light" => ElementTheme.Light,
        _ => ElementTheme.Default,
    };

    // Editor
    public Hotkey EditorHotkey { get => Get("jffz_editor_hotkey", DefaultEditorHotkey); set => Set("jffz_editor_hotkey", EditorHotkey, value); }

    public Hotkey DefaultEditorHotkey { get; } = new(true, false, false, true, 0xC0);

    /// <summary>Gets or sets where the editor opens: 0 on the monitor in use, 1 on the monitor with the mouse.</summary>
    public int EditorMonitorIndex { get => GetIndex("use_cursorpos_editor_startupscreen", true); set => SetIndex("use_cursorpos_editor_startupscreen", EditorMonitorIndex, value); }

    // Layouts
    public bool QuickLayoutSwitch { get => Get("jffz_quickLayoutSwitch", true); set => Set("jffz_quickLayoutSwitch", QuickLayoutSwitch, value); }

    public bool FlashZonesOnQuickSwitch { get => Get("jffz_flashZonesOnQuickSwitch", true); set => Set("jffz_flashZonesOnQuickSwitch", FlashZonesOnQuickSwitch, value); }

    public bool QuickLayoutSwitchWin { get => HasQuickSwitchKey(Win); set => SetQuickSwitchKey(Win, value); }

    public bool QuickLayoutSwitchCtrl { get => HasQuickSwitchKey(Ctrl); set => SetQuickSwitchKey(Ctrl, value); }

    public bool QuickLayoutSwitchAlt { get => HasQuickSwitchKey(Alt); set => SetQuickSwitchKey(Alt, value); }

    public bool LayoutCycling { get => Get("jffz_layoutCycling", false); set => Set("jffz_layoutCycling", LayoutCycling, value); }

    public Hotkey NextLayoutHotkey { get => Get("jffz_nextLayout_hotkey", DefaultNextLayoutHotkey); set => Set("jffz_nextLayout_hotkey", NextLayoutHotkey, value); }

    public Hotkey DefaultNextLayoutHotkey { get; } = new(true, true, true, false, 0x22);

    public Hotkey PreviousLayoutHotkey { get => Get("jffz_prevLayout_hotkey", DefaultPreviousLayoutHotkey); set => Set("jffz_prevLayout_hotkey", PreviousLayoutHotkey, value); }

    public Hotkey DefaultPreviousLayoutHotkey { get; } = new(true, true, true, false, 0x21);

    public bool LayoutCyclingFavoritesOnly { get => Get("jffz_layoutCyclingFavoritesOnly", false); set => Set("jffz_layoutCyclingFavoritesOnly", LayoutCyclingFavoritesOnly, value); }

    // Zones
    public bool ShiftDrag { get => Get("jffz_shiftDrag", true); set => Set("jffz_shiftDrag", ShiftDrag, value); }

    public bool MouseSwitch { get => Get("jffz_mouseSwitch", false); set => Set("jffz_mouseSwitch", MouseSwitch, value); }

    public bool MiddleClickSpansZones { get => Get("jffz_mouseMiddleClickSpanningMultipleZones", false); set => Set("jffz_mouseMiddleClickSpanningMultipleZones", MiddleClickSpansZones, value); }

    public bool ShowOnAllMonitors { get => Get("jffz_show_on_all_monitors", false); set => Set("jffz_show_on_all_monitors", ShowOnAllMonitors, value); }

    public bool SpanZonesAcrossMonitors { get => Get("jffz_span_zones_across_monitors", false); set => Set("jffz_span_zones_across_monitors", SpanZonesAcrossMonitors, value); }

    public int OverlappingZonesIndex { get => Get("jffz_overlappingZonesAlgorithm", 0); set => Set("jffz_overlappingZonesAlgorithm", OverlappingZonesIndex, value); }

    /// <summary>Gets or sets the zone colors: 0 for custom ones, 1 for those of Windows.</summary>
    public int ZoneColorsIndex
    {
        get => GetIndex("jffz_systemTheme", true);
        set
        {
            SetIndex("jffz_systemTheme", ZoneColorsIndex, value);
            Notify(nameof(HasCustomColors));
        }
    }

    public bool HasCustomColors => ZoneColorsIndex == 0;

    public bool ShowZoneNumber { get => Get("jffz_showZoneNumber", true); set => Set("jffz_showZoneNumber", ShowZoneNumber, value); }

    public int ZoneOpacity { get => Get("jffz_highlight_opacity", 50); set => Set("jffz_highlight_opacity", ZoneOpacity, value); }

    public Color ZoneHighlightColor { get => GetColor("jffz_zoneHighlightColor", "#0078D7"); set => SetColor("jffz_zoneHighlightColor", ZoneHighlightColor, value); }

    public Color ZoneInactiveColor { get => GetColor("jffz_zoneColor", "#F5FCFF"); set => SetColor("jffz_zoneColor", ZoneInactiveColor, value); }

    public Color ZoneBorderColor { get => GetColor("jffz_zoneBorderColor", "#FFFFFF"); set => SetColor("jffz_zoneBorderColor", ZoneBorderColor, value); }

    public Color ZoneNumberColor { get => GetColor("jffz_zoneNumberColor", "#000000"); set => SetColor("jffz_zoneNumberColor", ZoneNumberColor, value); }

    // Windows
    public bool KeepWindowsInZonesOnScreenChange { get => Get("jffz_displayOrWorkAreaChange_moveWindows", true); set => Set("jffz_displayOrWorkAreaChange_moveWindows", KeepWindowsInZonesOnScreenChange, value); }

    public bool MoveWindowsOnLayoutChange { get => Get("jffz_zoneSetChange_moveWindows", false); set => Set("jffz_zoneSetChange_moveWindows", MoveWindowsOnLayoutChange, value); }

    public bool MoveNewWindowsToLastZone { get => Get("jffz_appLastZone_moveWindows", false); set => Set("jffz_appLastZone_moveWindows", MoveNewWindowsToLastZone, value); }

    public bool OpenWindowsOnActiveMonitor { get => Get("jffz_openWindowOnActiveMonitor", false); set => Set("jffz_openWindowOnActiveMonitor", OpenWindowsOnActiveMonitor, value); }

    public bool RestoreSize { get => Get("jffz_restoreSize", false); set => Set("jffz_restoreSize", RestoreSize, value); }

    public bool MakeDraggedWindowTransparent { get => Get("jffz_makeDraggedWindowTransparent", false); set => Set("jffz_makeDraggedWindowTransparent", MakeDraggedWindowTransparent, value); }

    public bool AllowChildWindowSnap { get => Get("jffz_allowChildWindowSnap", false); set => Set("jffz_allowChildWindowSnap", AllowChildWindowSnap, value); }

    public bool DisableRoundCorners { get => Get("jffz_disableRoundCornersOnSnap", false); set => Set("jffz_disableRoundCornersOnSnap", DisableRoundCorners, value); }

    public bool HasRoundCorners { get; } = OperatingSystem.IsWindowsVersionAtLeast(10, 0, 22000);

    public bool WindowSwitching { get => Get("jffz_windowSwitching", true); set => Set("jffz_windowSwitching", WindowSwitching, value); }

    public Hotkey NextWindowHotkey { get => Get("jffz_nextTab_hotkey", DefaultNextWindowHotkey); set => Set("jffz_nextTab_hotkey", NextWindowHotkey, value); }

    public Hotkey DefaultNextWindowHotkey { get; } = new(true, false, false, false, 0x22);

    public Hotkey PreviousWindowHotkey { get => Get("jffz_prevTab_hotkey", DefaultPreviousWindowHotkey); set => Set("jffz_prevTab_hotkey", PreviousWindowHotkey, value); }

    public Hotkey DefaultPreviousWindowHotkey { get; } = new(true, false, false, false, 0x21);

    public bool MonitorRotation { get => Get("jffz_monitorRotation", false); set => Set("jffz_monitorRotation", MonitorRotation, value); }

    public Hotkey MonitorRotationHotkey { get => Get("jffz_monitorRotation_hotkey", DefaultMonitorRotationHotkey); set => Set("jffz_monitorRotation_hotkey", MonitorRotationHotkey, value); }

    public Hotkey DefaultMonitorRotationHotkey { get; } = new(false, false, true, false, 'X');

    public bool ZoneMoving { get => Get("jffz_zoneMoving", false); set => Set("jffz_zoneMoving", ZoneMoving, value); }

    public Hotkey NextZoneHotkey { get => Get("jffz_nextZone_hotkey", DefaultNextZoneHotkey); set => Set("jffz_nextZone_hotkey", NextZoneHotkey, value); }

    public Hotkey DefaultNextZoneHotkey { get; } = new(true, true, true, false, 0xBE);

    public Hotkey PreviousZoneHotkey { get => Get("jffz_prevZone_hotkey", DefaultPreviousZoneHotkey); set => Set("jffz_prevZone_hotkey", PreviousZoneHotkey, value); }

    public Hotkey DefaultPreviousZoneHotkey { get; } = new(true, true, true, false, 0xBC);

    public bool ZoneMovingAcrossMonitors { get => Get("jffz_zoneMovingAcrossMonitors", false); set => Set("jffz_zoneMovingAcrossMonitors", ZoneMovingAcrossMonitors, value); }

    public bool OverrideSnapHotkeys { get => Get("jffz_overrideSnapHotkeys", false); set => Set("jffz_overrideSnapHotkeys", OverrideSnapHotkeys, value); }

    /// <summary>Gets or sets how Win+arrow moves a window: 0 by zone number, 1 by position.</summary>
    public int MoveWindowsIndex { get => GetIndex("jffz_moveWindowsBasedOnPosition", false); set => SetIndex("jffz_moveWindowsBasedOnPosition", MoveWindowsIndex, value); }

    public bool MoveWindowsAcrossMonitors { get => Get("jffz_moveWindowAcrossMonitors", false); set => Set("jffz_moveWindowAcrossMonitors", MoveWindowsAcrossMonitors, value); }

    // Excluded apps
    public string ExcludedApps { get => Get("jffz_excluded_apps", string.Empty); set => Set("jffz_excluded_apps", ExcludedApps, value); }

    private int QuickSwitchKeys => Get("jffz_quickLayoutSwitchModifiers", Win | Ctrl | Alt);

    public void OpenEditor()
    {
        using var toggleEditor = new EventWaitHandle(false, EventResetMode.AutoReset, Constants.ToggleEditorEvent);
        toggleEditor.Set();
    }

    private bool HasQuickSwitchKey(int key) => (QuickSwitchKeys & key) != 0;

    private void SetQuickSwitchKey(int key, bool on, [CallerMemberName] string property = "")
    {
        // Without any key held, typing a number would switch layouts. The last checkbox goes back to checked.
        var keys = on ? QuickSwitchKeys | key : QuickSwitchKeys & ~key;
        if (keys == 0)
        {
            Notify(property);
        }
        else
        {
            Set("jffz_quickLayoutSwitchModifiers", QuickSwitchKeys, keys, property);
        }
    }

    // A yes or no setting shown as a list of two.
    private int GetIndex(string name, bool defaultValue) => Get(name, defaultValue) ? 1 : 0;

    private void SetIndex(string name, int current, int value, [CallerMemberName] string property = "") => Set(name, current == 1, value == 1, property);

    private Color GetColor(string name, string defaultValue) => ParseColor(Get(name, defaultValue)) ?? ParseColor(defaultValue)!.Value;

    private void SetColor(string name, Color current, Color value, [CallerMemberName] string property = "") => Set(name, ToHex(current), ToHex(value), property);

    private static string ToHex(Color color) => $"#{color.R:X2}{color.G:X2}{color.B:X2}";

    private static Color? ParseColor(string hex) =>
        hex.Length == 7 && int.TryParse(hex.AsSpan(1), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out var rgb)
            ? Color.FromArgb(255, (byte)(rgb >> 16), (byte)(rgb >> 8), (byte)rgb)
            : null;

    // The app's settings are plain values. The engine's are {"properties":{"name":{"value":...}}}.
    private T GetApp<T>(string name, T defaultValue) => _app.Get(file => file[name], defaultValue);

    private void SetApp<T>(string name, T current, T value, [CallerMemberName] string property = "")
    {
        if (!Equals(current, value))
        {
            _app.Change(file => file[name] = JsonSerializer.SerializeToNode(value));
            Notify(property);
        }
    }

    private T Get<T>(string name, T defaultValue) => _zones.Get(file => file["properties"]?[name]?["value"], defaultValue);

    private void Set<T>(string name, T current, T value, [CallerMemberName] string property = "")
    {
        if (!Equals(current, value))
        {
            _zones.Change(file =>
            {
                var properties = file["properties"] as JsonObject;
                if (properties == null)
                {
                    file["properties"] = properties = [];
                }

                properties[name] = new JsonObject { ["value"] = JsonSerializer.SerializeToNode(value) };
            });
            Notify(property);
        }
    }

    private void Notify(string property) => PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(property));
}
