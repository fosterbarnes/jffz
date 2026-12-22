#pragma once

// Names shared by jffz.exe, jffz.Engine.exe and, through src\shared\Constants.cs, the C# apps.
namespace Constants
{
    // Shown to people. Also the settings folder in %LOCALAPPDATA% and the startup entry.
    constexpr wchar_t AppName[] = L"JustFuckingFancyZones";

    constexpr wchar_t EngineExeName[] = L"jffz.Engine.exe";
    constexpr wchar_t EditorExeName[] = L"jffz.Editor.exe";
    constexpr wchar_t SettingsExeName[] = L"Settings\\jffz.Settings.exe";

    constexpr wchar_t ToggleEditorEvent[] = L"Local\\jffz-ToggleEditor-5b0c7a4e-1f0e-4a63-9d0c-3a1c6a2f7b11";
    constexpr wchar_t ExitEngineEvent[] = L"Local\\jffz-ExitEngine-0e9a5d3c-6b7f-4f5e-8c1b-94d2e7a60f22";

    constexpr wchar_t AppMutex[] = L"Local\\jffz-App-c46f1e02-93ab-4d7c-b8e5-2f60a7d91c44";

    // Microsoft's own mutex: only one engine may snap windows, theirs or this one.
    constexpr wchar_t EngineMutex[] = L"Local\\PowerToys_FancyZones_InstanceMutex";
}
