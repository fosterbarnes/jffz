#include "pch.h"
#include "Startup.h"

#include <filesystem>
#include <format>
#include <taskschd.h>
#include <wil/com.h>
#include <wil/registry.h>
#include <wil/resource.h>
#include <wil/token_helpers.h>
#include <sddl.h>

#include <jffzLib/common/constants.h>
#include <jffzLib/common/Logger.h>

#pragma comment(lib, "taskschd.lib")

namespace
{
    constexpr wchar_t RunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
    constexpr wchar_t ApprovedKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";

    // Priority 4 is normal. The default, 7, would run the app and its engine as background work.
    constexpr wchar_t TaskXml[] = LR"(<Task version="1.2" xmlns="http://schemas.microsoft.com/windows/2004/02/mit/task">
<Triggers><LogonTrigger><UserId>{0}</UserId></LogonTrigger></Triggers>
<Principals><Principal id="Author"><UserId>{0}</UserId><LogonType>InteractiveToken</LogonType><RunLevel>LeastPrivilege</RunLevel></Principal></Principals>
<Settings><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries><ExecutionTimeLimit>PT0S</ExecutionTimeLimit><Priority>4</Priority></Settings>
<Actions Context="Author"><Exec><Command>{1}</Command></Exec></Actions>
</Task>)";

    std::wstring UserSid()
    {
        const auto user = wil::get_token_information<TOKEN_USER>();
        wil::unique_hlocal_string sid;
        THROW_IF_WIN32_BOOL_FALSE(ConvertSidToStringSidW(user->User.Sid, &sid));
        return sid.get();
    }

    // Tasks are shared by everyone on the PC, so each person needs their own name.
    std::wstring TaskName()
    {
        return std::wstring(Constants::AppName) + L"-" + UserSid();
    }

    wil::com_ptr<ITaskFolder> TaskFolder()
    {
        const auto service = wil::CoCreateInstance<ITaskService>(CLSID_TaskScheduler);
        const VARIANT none{};
        THROW_IF_FAILED(service->Connect(none, none, none, none));
        wil::com_ptr<ITaskFolder> folder;
        THROW_IF_FAILED(service->GetFolder(wil::make_bstr(L"\\").get(), &folder));
        return folder;
    }

    // The exe an enabled task starts, or nothing.
    std::optional<std::wstring> TaskExe()
    try
    {
        wil::com_ptr<IRegisteredTask> task;
        VARIANT_BOOL enabled = VARIANT_FALSE;
        if (FAILED(TaskFolder()->GetTask(wil::make_bstr(TaskName().c_str()).get(), &task)) ||
            FAILED(task->get_Enabled(&enabled)) || !enabled)
        {
            return std::nullopt;
        }

        wil::com_ptr<ITaskDefinition> definition;
        wil::com_ptr<IActionCollection> actions;
        wil::com_ptr<IAction> action;
        wil::unique_bstr path;
        THROW_IF_FAILED(task->get_Definition(&definition));
        THROW_IF_FAILED(definition->get_Actions(&actions));
        THROW_IF_FAILED(actions->get_Item(1, &action));
        THROW_IF_FAILED(action.query<IExecAction>()->get_Path(&path));
        return path ? path.get() : L"";
    }
    catch (...)
    {
        Logger::error(L"Failed to read the startup task: {:#x}", static_cast<unsigned>(wil::ResultFromCaughtException()));
        return std::nullopt;
    }

    bool CreateTask()
    try
    {
        std::wstring exe;
        for (const wchar_t letter : wil::GetModuleFileNameW<std::wstring>())
        {
            exe += letter == L'&' ? L"&amp;" : std::wstring(1, letter); // the only XML character a path can hold
        }

        const auto sid = UserSid();
        // Full access for the user, so the app can still change a task it made while elevated.
        const auto access = wil::make_bstr(std::format(L"D:(A;;FA;;;SY)(A;;FA;;;BA)(A;;FA;;;{})", sid).c_str());
        VARIANT accessValue{};
        accessValue.vt = VT_BSTR;
        accessValue.bstrVal = access.get();
        wil::com_ptr<IRegisteredTask> task;
        THROW_IF_FAILED(TaskFolder()->RegisterTask(wil::make_bstr(TaskName().c_str()).get(),
                                                  wil::make_bstr(std::format(TaskXml, sid, exe).c_str()).get(),
                                                  TASK_CREATE_OR_UPDATE,
                                                  VARIANT{},
                                                  VARIANT{},
                                                  TASK_LOGON_INTERACTIVE_TOKEN,
                                                  accessValue,
                                                  &task));
        return true;
    }
    catch (...)
    {
        Logger::warn(L"Failed to create the startup task, using the Run key: {:#x}", static_cast<unsigned>(wil::ResultFromCaughtException()));
        return false;
    }

    void DeleteTask()
    try
    {
        const HRESULT result = TaskFolder()->DeleteTask(wil::make_bstr(TaskName().c_str()).get(), 0);
        THROW_HR_IF(result, FAILED(result) && result != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND));
    }
    catch (...)
    {
        Logger::error(L"Failed to remove the startup task: {:#x}", static_cast<unsigned>(wil::ResultFromCaughtException()));
    }

    std::optional<std::wstring> RunEntryExe()
    {
        const auto command = wil::reg::try_get_value_string(HKEY_CURRENT_USER, RunKey, Constants::AppName);
        return command ? std::optional(command->substr(1, command->rfind(L'"') - 1)) : std::nullopt;
    }

    void SetRunEntry(bool on)
    {
        const auto command = L"\"" + wil::GetModuleFileNameW<std::wstring>() + L"\"";
        const HRESULT result = on ? wil::reg::set_value_string_nothrow(HKEY_CURRENT_USER, RunKey, Constants::AppName, command.c_str()) :
                                    HRESULT_FROM_WIN32(RegDeleteKeyValueW(HKEY_CURRENT_USER, RunKey, Constants::AppName));
        if (FAILED(result) && result != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
        {
            Logger::error(L"Failed to turn the startup entry {}: {:#x}", on ? L"on" : L"off", static_cast<unsigned>(result));
        }
    }

    // Task Manager keeps its own switch for Run entries. An odd first byte means off.
    bool IsRunEntryOffInTaskManager()
    {
        BYTE state[64]{};
        DWORD size = sizeof(state);
        return RegGetValueW(HKEY_CURRENT_USER, ApprovedKey, Constants::AppName, RRF_RT_REG_BINARY, nullptr, state, &size) == ERROR_SUCCESS && (state[0] & 1);
    }
}

bool Startup::IsOn()
{
    return RunEntryExe().has_value() || TaskExe().has_value();
}

void Startup::Set(bool on)
{
    // Never both: the second start would open Settings.
    if (on)
    {
        SetRunEntry(!CreateTask());
    }
    else
    {
        DeleteTask();
        SetRunEntry(false);
    }
}

void Startup::Repair()
{
    if (const auto exe = RunEntryExe())
    {
        const bool isThisExe = _wcsicmp(exe->c_str(), wil::GetModuleFileNameW<std::wstring>().c_str()) == 0;
        if (!std::filesystem::exists(*exe) || (isThisExe && !IsRunEntryOffInTaskManager()))
        {
            Set(true);
        }
    }
    else if (const auto taskExe = TaskExe(); taskExe && !std::filesystem::exists(*taskExe))
    {
        Set(true);
    }
}
