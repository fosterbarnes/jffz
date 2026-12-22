using System;
using System.Runtime.InteropServices;

namespace jffz.Settings;

/// <summary>
/// Sees every key before Windows and other apps do, so shortcuts that already do something can be typed too.
/// The handler returns true to keep a key to itself.
/// </summary>
internal sealed partial class KeyboardHook : IDisposable
{
    private const int LowLevelKeyboard = 13;
    private const int KeyDown = 0x100;
    private const int SystemKeyDown = 0x104;
    private const int KeyboardInput = 1;
    private const uint KeyUpFlag = 2;

    // Marks the keys sent by Send, which the hook lets through.
    private const nuint OwnKey = 0x5555;

    private readonly Func<int, bool, bool> _onKey;
    private readonly HookProc _hookProc; // keeps the callback alive while Windows uses it
    private readonly nint _hook;

    public KeyboardHook(Func<int, bool, bool> onKey)
    {
        _onKey = onKey;
        _hookProc = OnHook;
        _hook = SetWindowsHookExW(LowLevelKeyboard, _hookProc, 0, 0);
    }

    private delegate nint HookProc(int code, nint message, nint data);

    public static bool IsDown(int key) => (GetAsyncKeyState(key) & 0x8000) != 0;

    public static bool IsOwnWindowActive()
    {
        _ = GetWindowThreadProcessId(GetForegroundWindow(), out var process);
        return process == Environment.ProcessId;
    }

    /// <summary>Presses or releases a key for Windows and the focused control, past the hook.</summary>
    public static void Send(int key, bool down)
    {
        var input = new Input
        {
            Type = KeyboardInput,
            Key = (ushort)key,
            Flags = down ? 0 : KeyUpFlag,
            ExtraInfo = OwnKey,
        };
        _ = SendInput(1, input, Marshal.SizeOf<Input>());
    }

    public void Dispose() => UnhookWindowsHookEx(_hook);

    private nint OnHook(int code, nint message, nint data)
    {
        if (code == 0)
        {
            var key = Marshal.PtrToStructure<KeyData>(data);
            if (key.ExtraInfo != OwnKey && _onKey((int)key.Code, message is KeyDown or SystemKeyDown))
            {
                return 1;
            }
        }

        return CallNextHookEx(0, code, message, data);
    }

    [LibraryImport("user32.dll")]
    private static partial nint SetWindowsHookExW(int type, HookProc hookProc, nint module, uint thread);

    [LibraryImport("user32.dll")]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static partial bool UnhookWindowsHookEx(nint hook);

    [LibraryImport("user32.dll")]
    private static partial nint CallNextHookEx(nint hook, int code, nint message, nint data);

    [LibraryImport("user32.dll")]
    private static partial short GetAsyncKeyState(int key);

    [LibraryImport("user32.dll")]
    private static partial nint GetForegroundWindow();

    [LibraryImport("user32.dll")]
    private static partial uint GetWindowThreadProcessId(nint window, out int process);

    [LibraryImport("user32.dll")]
    private static partial uint SendInput(uint count, in Input input, int size);

    // KBDLLHOOKSTRUCT
    private readonly record struct KeyData(uint Code, uint ScanCode, uint Flags, uint Time, nuint ExtraInfo);

    // INPUT with a KEYBDINPUT in it. The size is that of the biggest kind of input, a mouse one.
    [StructLayout(LayoutKind.Explicit, Size = 40)]
    private struct Input
    {
        [FieldOffset(0)]
        public uint Type;
        [FieldOffset(8)]
        public ushort Key;
        [FieldOffset(12)]
        public uint Flags;
        [FieldOffset(24)]
        public nuint ExtraInfo;
    }
}
