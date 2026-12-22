#include "pch.h"
#include "Startup.h"

#include <filesystem>
#include <wil/registry.h>

#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>

namespace
{
    constexpr wchar_t RunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

    std::wstring Command()
    {
        return L"\"" + wil::GetModuleFileNameW<std::wstring>() + L"\"";
    }
}

bool Startup::IsOn()
{
    return wil::reg::try_get_value_string(HKEY_CURRENT_USER, RunKey, Constants::AppName).has_value();
}

void Startup::Set(bool on)
{
    const HRESULT result = on ? wil::reg::set_value_string_nothrow(HKEY_CURRENT_USER, RunKey, Constants::AppName, Command().c_str()) :
                                HRESULT_FROM_WIN32(RegDeleteKeyValueW(HKEY_CURRENT_USER, RunKey, Constants::AppName));
    if (FAILED(result) && result != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
    {
        Logger::error(L"Failed to turn the startup entry {}: {:#x}", on ? L"on" : L"off", static_cast<unsigned>(result));
    }
}

void Startup::Repair()
{
    const auto command = wil::reg::try_get_value_string(HKEY_CURRENT_USER, RunKey, Constants::AppName);
    if (command && !std::filesystem::exists(command->substr(1, command->rfind(L'"') - 1)))
    {
        Set(true);
    }
}
