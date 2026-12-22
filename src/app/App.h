#pragma once

#include <memory>
#include <shellapi.h>

#include "AppSettings.h"
#include "EngineProcess.h"
#include "SettingsWindow.h"

class FileWatcher;

// The tray icon. It runs the engine and opens Settings and the layout editor.
class App
{
public:
    explicit App(const AppSettings& settings);
    ~App();

    // Asks the copy that is already running to open Settings.
    static void OpenSettingsOfRunningApp();

    // Closes the copy that is already running, if there is one.
    static void CloseRunningApp();

    void OpenSettings() { m_settingsWindow.Open(); }

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    LRESULT HandleMessage(UINT message, WPARAM wparam, LPARAM lparam);

    void ApplySettings();
    void AddIcon();
    void OnIconMessage(UINT message);
    void OnCommand(UINT command);

    AppSettings m_settings;
    EngineProcess m_engine;
    SettingsWindow m_settingsWindow;
    std::unique_ptr<FileWatcher> m_settingsWatcher;

    HWND m_window = nullptr;
    UINT m_taskbarCreated = 0;
    NOTIFYICONDATAW m_icon{};
    bool m_iconAdded = false;
    bool m_systemSessionEnding = false;
};
