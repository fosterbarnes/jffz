using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Windows.System;

namespace jffz.Settings.Controls;

/// <summary>A key in the dialog. It turns red when the shortcut can't be used.</summary>
public sealed record ShortcutDialogKey(string Name, bool IsError);

/// <summary>Records a new shortcut from the keys the user holds.</summary>
public sealed partial class ShortcutDialog : ContentDialog
{
    private const int HotkeyAlreadyRegistered = 1409;

    private readonly Hotkey _current;
    private readonly Hotkey _default;

    // Modifiers that Windows thinks are held. It has to hear when they are released.
    private readonly HashSet<VirtualKey> _heldInWindows = [];

    private Hotkey _held = Hotkey.None;
    private Hotkey _typed;
    private Hotkey? _replacement;

    public ShortcutDialog(Hotkey current, Hotkey defaultShortcut)
    {
        _current = _typed = current;
        _default = defaultShortcut;
        InitializeComponent();
        ShowTyped();
    }

    /// <summary>Shows the dialog and returns the new shortcut, or the current one after Cancel.</summary>
    public async Task<Hotkey> GetShortcutAsync()
    {
        VirtualKey[] modifiers = [VirtualKey.LeftWindows, VirtualKey.RightWindows, VirtualKey.Control, VirtualKey.Menu, VirtualKey.Shift];
        _heldInWindows.UnionWith(modifiers.Where(key => KeyboardHook.IsDown((int)key)));

        using var hook = new KeyboardHook(OnKey);
        return await ShowAsync() == ContentDialogResult.Primary ? _typed : _replacement ?? _current;
    }

    private void OnReset(object sender, RoutedEventArgs e) => CloseWith(_default);

    private void OnClear(object sender, RoutedEventArgs e) => CloseWith(Hotkey.None);

    private void CloseWith(Hotkey shortcut)
    {
        _replacement = shortcut;
        Hide();
    }

    private bool OnKey(int code, bool down)
    {
        // Typing in another app, or pressing Save or Cancel with the keyboard.
        if (!KeyboardHook.IsOwnWindowActive() || FocusManager.GetFocusedElement(XamlRoot)?.GetType() == typeof(Button))
        {
            return false;
        }

        // Tab and Shift+Tab still move the focus. Windows hasn't seen the Shift key yet.
        if (code == (int)VirtualKey.Tab && (_held with { Code = code }).MovesFocus)
        {
            if (_held.Shift && _heldInWindows.Add(VirtualKey.Shift))
            {
                KeyboardHook.Send((int)VirtualKey.Shift, down: true);
            }

            _held = Hotkey.None;
            return false;
        }

        var key = (VirtualKey)code switch
        {
            VirtualKey.LeftControl or VirtualKey.RightControl => VirtualKey.Control,
            VirtualKey.LeftMenu or VirtualKey.RightMenu => VirtualKey.Menu,
            VirtualKey.LeftShift or VirtualKey.RightShift => VirtualKey.Shift,
            var other => other,
        };

        if (!down && _heldInWindows.Remove(key))
        {
            KeyboardHook.Send(code, down: false);
        }

        _held = key switch
        {
            VirtualKey.LeftWindows or VirtualKey.RightWindows => _held with { Win = down },
            VirtualKey.Control => _held with { Ctrl = down },
            VirtualKey.Menu => _held with { Alt = down },
            VirtualKey.Shift => _held with { Shift = down },
            VirtualKey.Escape => Hotkey.None,
            _ => _held with { Code = down ? code : 0 },
        };

        // What was typed stays after the keys are released.
        if (down && _held != _typed)
        {
            _typed = _held;
            ShowTyped();
        }

        return true;
    }

    private void ShowTyped()
    {
        var isError = _typed.Code != 0 && !_typed.IsValid;
        Keys.ItemsSource = _typed.Keys.Select(key => new ShortcutDialogKey(key, isError)).ToList();
        ClearButton.Visibility = _typed == Hotkey.None ? Visibility.Collapsed : Visibility.Visible;
        IsPrimaryButtonEnabled = _typed.IsValid;

        Notice.Show(
            isError ? "This isn't a valid shortcut."
            : _typed != _current && IsTaken(_typed) ? "This shortcut is already in use."
            : _typed.IsAltGr ? "Ctrl + Alt is the same as Alt Gr on some keyboards, so this shortcut can block a character there."
            : null,
            isError);
    }

    // Windows only says so when another program, or the engine itself, already has the shortcut.
    private static bool IsTaken(Hotkey shortcut)
    {
        if (!shortcut.IsValid)
        {
            return false;
        }

        const int id = 1;
        var modifiers = (shortcut.Alt ? 1u : 0) | (shortcut.Ctrl ? 2u : 0) | (shortcut.Shift ? 4u : 0) | (shortcut.Win ? 8u : 0);
        if (RegisterHotKey(0, id, modifiers, (uint)shortcut.Code))
        {
            UnregisterHotKey(0, id);
            return false;
        }

        return Marshal.GetLastPInvokeError() == HotkeyAlreadyRegistered;
    }

    [LibraryImport("user32.dll", SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool RegisterHotKey(nint window, int id, uint modifiers, uint code);

    [LibraryImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool UnregisterHotKey(nint window, int id);
}
