#pragma once

#include <jffzLib/common/SettingsFolder.h>

namespace NonLocalizable
{
    namespace LastUsedVirtualDesktop
    {
        const static wchar_t* LastUsedVirtualDesktopID = L"last-used-virtual-desktop";
    }
}

class LastUsedVirtualDesktop
{
public:
    static LastUsedVirtualDesktop& instance();

    inline static std::wstring LastUsedVirtualDesktopFileName()
    {
        std::wstring saveFolderPath = SettingsFolder::Zones();
        return saveFolderPath + L"\\last-used-virtual-desktop.json";
    }

    void LoadData();
    void SaveData() const;

    GUID GetId() const;
    void SetId(GUID id);

private:
    LastUsedVirtualDesktop() = default;
    ~LastUsedVirtualDesktop() = default;

    GUID m_id{};
};
