#include "pch.h"
#include "SettingsFolder.h"

#include <filesystem>
#include <wil/stl.h>
#include <wil/win32_helpers.h>

#include <jffzLib/common/constants.h>

namespace
{
    std::wstring s_root;

    std::wstring Create(const std::wstring& path)
    {
        std::error_code error;
        std::filesystem::create_directories(path, error);
        return path;
    }

    std::wstring DefaultRoot()
    {
        return wil::GetEnvironmentVariableW<std::wstring>(L"LOCALAPPDATA") + L"\\" + Constants::AppName;
    }
}

std::wstring SettingsFolder::Root()
{
    static const std::wstring defaultRoot = DefaultRoot();
    return Create(s_root.empty() ? defaultRoot : s_root);
}

std::wstring SettingsFolder::Zones()
{
    return Create(Root() + L"\\jffz");
}

std::wstring SettingsFolder::Logs()
{
    return Create(Root() + L"\\logs");
}

void SettingsFolder::SetRoot(const std::wstring& path)
{
    s_root = path;
}
