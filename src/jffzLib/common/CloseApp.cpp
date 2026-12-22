#include "pch.h"
#include "CloseApp.h"

#include <algorithm>
#include <TlHelp32.h>

#include "process_path.h"

namespace
{
    std::wstring Lowercase(std::wstring text)
    {
        CharLowerBuffW(text.data(), static_cast<DWORD>(text.size()));
        return text;
    }

    // Goes by name as well as folder: people run the portable copy from folders with other programs.
    // Version 0.1.0 named its processes PowerToys.*.
    std::vector<wil::unique_process_handle> OpenAppProcesses(const std::wstring& folder)
    {
        std::vector<wil::unique_process_handle> processes;
        const wil::unique_tool_help_snapshot snapshot{ CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0) };
        PROCESSENTRY32W entry{ sizeof(entry) };
        for (BOOL found = Process32FirstW(snapshot.get(), &entry); found; found = Process32NextW(snapshot.get(), &entry))
        {
            const auto name = Lowercase(entry.szExeFile);
            if (!name.starts_with(L"jffz.") && !name.starts_with(L"powertoys.") && name != L"fancyzones.exe")
            {
                continue;
            }

            wil::unique_process_handle process{ OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE, FALSE, entry.th32ProcessID) };
            std::wstring path;
            if (process && SUCCEEDED(wil::QueryFullProcessImageNameW(process.get(), 0, path)) && Lowercase(path).starts_with(folder))
            {
                processes.push_back(std::move(process));
            }
        }
        return processes;
    }
}

void CloseApp(HWND window, UINT message, WPARAM wparam)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    const wil::unique_process_handle app{ OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid) };
    std::wstring path;
    if (!app || FAILED(wil::QueryFullProcessImageNameW(app.get(), 0, path)))
    {
        return;
    }

    const auto processes = OpenAppProcesses(Lowercase(path.substr(0, path.find_last_of(L'\\') + 1)));
    PostMessageW(window, message, wparam, 0);

    const auto deadline = GetTickCount64() + 10000;
    for (const auto& process : processes)
    {
        const auto now = GetTickCount64();
        if (WaitForSingleObject(process.get(), now < deadline ? static_cast<DWORD>(deadline - now) : 0) != WAIT_OBJECT_0)
        {
            TerminateProcess(process.get(), 1);
            WaitForSingleObject(process.get(), 2000);
        }
    }
}
