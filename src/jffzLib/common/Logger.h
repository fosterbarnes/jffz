#pragma once

#include <format>
#include <string>
#include <string_view>

// Writes one file per process and day to %LOCALAPPDATA%\JustFuckingFancyZones\logs.
// Nothing is written before init().
class Logger
{
public:
    static void init(std::wstring_view processName);

#define LOGGER_LEVEL(name)                                                  \
    template<typename... Args>                                              \
    static void name(std::wformat_string<Args...> message, Args&&... args)  \
    {                                                                       \
        write(L## #name, std::format(message, std::forward<Args>(args)...)); \
    }

    LOGGER_LEVEL(trace)
    LOGGER_LEVEL(info)
    LOGGER_LEVEL(warn)
    LOGGER_LEVEL(error)
    LOGGER_LEVEL(critical)
#undef LOGGER_LEVEL

private:
    static void write(std::wstring_view level, std::wstring_view message) noexcept;
};
