#pragma once

#include <string>

// The app's own settings.json in the settings folder. The Settings window writes it too.
struct AppSettings
{
    bool enabled = true; // run the engine
    bool startup = true; // start with Windows
    bool runElevated = false; // no switch in Settings, but honored
    std::wstring theme = L"system"; // only the Settings window uses it

    static std::wstring FileName();
    static bool Exists();

    // Keeps the current values when the file can't be read, such as while it is being written.
    void Load();
    void Save() const;
};
