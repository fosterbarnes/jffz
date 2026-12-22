using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace jffz.Settings;

/// <summary>What a key is called. Letters and symbols follow the keyboard layout.</summary>
internal static partial class KeyNames
{
    private const int CapsLock = 0x14;
    private const uint DontChangeKeyboardState = 1 << 2;

    private static readonly Dictionary<int, string> Names = new()
    {
        [0x03] = "Break",
        [0x08] = "Backspace",
        [0x09] = "Tab",
        [0x0C] = "Clear",
        [0x0D] = "Enter",
        [0x13] = "Pause",
        [0x14] = "Caps Lock",
        [0x20] = "Space",
        [0x21] = "PgUp",
        [0x22] = "PgDn",
        [0x23] = "End",
        [0x24] = "Home",
        [0x25] = "Left",
        [0x26] = "Up",
        [0x27] = "Right",
        [0x28] = "Down",
        [0x29] = "Select",
        [0x2A] = "Print",
        [0x2B] = "Execute",
        [0x2C] = "Print Screen",
        [0x2D] = "Insert",
        [0x2E] = "Delete",
        [0x2F] = "Help",
        [0x5D] = "Apps/Menu",
        [0x5F] = "Sleep",
        [0x6C] = "Separator",
        [0x6D] = "- (Subtract)",
        [0x6E] = ". (Numpad)",
        [0x90] = "Num Lock",
        [0x91] = "Scroll Lock",
        [0xA6] = "Browser Back",
        [0xA7] = "Browser Forward",
        [0xA8] = "Browser Refresh",
        [0xA9] = "Browser Stop",
        [0xAA] = "Browser Search",
        [0xAB] = "Browser Favorites",
        [0xAC] = "Browser Home",
        [0xAD] = "Volume Mute",
        [0xAE] = "Volume Down",
        [0xAF] = "Volume Up",
        [0xB0] = "Next Track",
        [0xB1] = "Previous Track",
        [0xB2] = "Stop Media",
        [0xB3] = "Play/Pause Media",
        [0xB4] = "Start Mail",
        [0xB5] = "Select Media",
        [0xB6] = "Start App 1",
        [0xB7] = "Start App 2",
        [0xF6] = "Attn",
        [0xF7] = "CrSel",
        [0xF8] = "ExSel",
        [0xF9] = "Erase EOF",
        [0xFA] = "Play",
        [0xFB] = "Zoom",
        [0xFD] = "PA1",
        [0xFE] = "Clear",
    };

    public static string Get(int code) => code switch
    {
        >= 0x60 and <= 0x69 => $"NumPad {code - 0x60}",
        >= 0x70 and <= 0x87 => $"F{code - 0x6F}",
        _ => Names.TryGetValue(code, out var name) ? name : FromKeyboardLayout(code),
    };

    private static unsafe string FromKeyboardLayout(int code)
    {
        // Caps Lock makes the letters uppercase.
        var pressedKeys = stackalloc byte[256];
        new Span<byte>(pressedKeys, 256).Clear();
        pressedKeys[CapsLock] = 1;

        var text = stackalloc char[3];
        var layout = GetKeyboardLayout(0);
        var length = ToUnicodeEx((uint)code, MapVirtualKeyExW((uint)code, 0, layout), pressedKeys, text, 3, DontChangeKeyboardState, layout);

        // Below zero is a dead key, such as an accent that waits for its letter.
        return length == 0 ? $"VK {code}" : new string(text, 0, Math.Abs(length));
    }

    [LibraryImport("user32.dll")]
    private static partial nint GetKeyboardLayout(uint thread);

    [LibraryImport("user32.dll")]
    private static partial uint MapVirtualKeyExW(uint code, uint mapType, nint layout);

    [LibraryImport("user32.dll")]
    private static unsafe partial int ToUnicodeEx(uint code, uint scanCode, byte* pressedKeys, char* text, int textSize, uint flags, nint layout);
}
