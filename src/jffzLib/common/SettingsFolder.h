#pragma once

#include <string>

// Where everything the app saves lives. Each function creates its folder when it is missing.
namespace SettingsFolder
{
    // %LOCALAPPDATA%\JustFuckingFancyZones, with the app's own settings.json.
    std::wstring Root();

    // Root()\jffz: the engine's settings.json, layouts and window history.
    std::wstring Zones();

    std::wstring Logs();

    // Unit tests use a temporary folder, so they never touch real settings.
    void SetRoot(const std::wstring& path);
}
