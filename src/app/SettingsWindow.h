#pragma once

#include <wil/resource.h>

// The Settings window, which is its own process.
class SettingsWindow
{
public:
    // Brings the window to the front when it is already open.
    void Open();
    void Close();

private:
    HWND Find() const;

    wil::unique_process_information m_process;
};
