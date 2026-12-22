#pragma once

#include <string>
#include <system_error>
#include <windows.h>

inline std::wstring get_last_error_or_default(DWORD error)
{
    const auto message = std::system_category().message(static_cast<int>(error));
    return { message.begin(), message.end() };
}
