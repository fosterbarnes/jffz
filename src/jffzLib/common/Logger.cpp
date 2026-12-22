#include "pch.h"
#include "Logger.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <mutex>

#include <jffzLib/common/SettingsFolder.h>

namespace
{
    constexpr auto KeepLogsFor = std::chrono::days(14);

    std::mutex s_mutex;
    std::wstring s_processName;

    void DeleteOldLogs(const std::filesystem::path& folder)
    {
        std::error_code error;
        const auto oldest = std::filesystem::file_time_type::clock::now() - KeepLogsFor;
        for (const auto& entry : std::filesystem::directory_iterator(folder, error))
        {
            if (entry.path().extension() == L".log" && entry.last_write_time(error) < oldest)
            {
                std::filesystem::remove(entry.path(), error);
            }
        }
    }

    LONG WINAPI LogCrash(EXCEPTION_POINTERS* info)
    {
        const auto address = reinterpret_cast<uintptr_t>(info->ExceptionRecord->ExceptionAddress);
        HMODULE module = nullptr;
        wchar_t modulePath[MAX_PATH] = L"unknown";
        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(address), &module))
        {
            GetModuleFileNameW(module, modulePath, MAX_PATH);
        }

        Logger::critical(L"Crashed with {:#x} at {}+{:#x}", info->ExceptionRecord->ExceptionCode, std::wstring_view(modulePath), address - reinterpret_cast<uintptr_t>(module));
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

void Logger::init(std::wstring_view processName)
{
    {
        std::scoped_lock lock(s_mutex);
        s_processName = processName;
        DeleteOldLogs(SettingsFolder::Logs());
    }

    SetUnhandledExceptionFilter(LogCrash);
    info(L"{} started", processName);
}

void Logger::write(std::wstring_view level, std::wstring_view message) noexcept
try
{
    // A crash can happen while this thread holds the lock, and logging it must not hang.
    std::unique_lock lock(s_mutex, std::defer_lock);
    if (!lock.try_lock() && level == L"critical")
    {
        return;
    }
    if (!lock.owns_lock())
    {
        lock.lock();
    }

    if (s_processName.empty())
    {
        return;
    }

    SYSTEMTIME now;
    GetLocalTime(&now);
    const auto day = std::format(L"{:04}-{:02}-{:02}", now.wYear, now.wMonth, now.wDay);
    const auto line = std::format(L"[{} {:02}:{:02}:{:02}.{:03}] [p-{}] [t-{}] [{}] {}\n", day, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, GetCurrentProcessId(), GetCurrentThreadId(), level, message);

    std::ofstream file(std::filesystem::path(SettingsFolder::Logs()) / (s_processName + L"_" + day + L".log"), std::ios::app | std::ios::binary);
    file << winrt::to_string(line);
}
catch (...)
{
}
