#pragma once

#include <filesystem>
#include <string>

// Everything that still knows the names older versions used: FancyZones.exe, its startup entry, its
// settings and the marks it left on windows. New code shouldn't need them.
namespace Legacy
{
    // Closes an older version that is running and takes over what it saved. Does nothing when there
    // is nothing to take over. Returns what it did, for the log.
    std::wstring Upgrade();

    // Closes a running FancyZones.exe from before the rename. Returns false when there is none.
    bool CloseOldApp();

    // The settings part of Upgrade(). Version 0.1.0 saved its settings in PowerToys' folder.
    // The old files are kept in <root>\old-settings.
    bool MoveSettings(const std::filesystem::path& root, const std::filesystem::path& powerToysFolder);

    // stickee versions before the rename only set these. They mean the same as
    // jffz_ExcludeFromAppZoneHistory and jffz_AppZoneHistoryKey.
    constexpr wchar_t ExcludeFromAppZoneHistoryProperty[] = L"FancyZones_ExcludeFromAppZoneHistory";
    constexpr wchar_t AppZoneHistoryKeyProperty[] = L"FancyZones_AppZoneHistoryKey";
}
