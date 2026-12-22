#include "pch.h"
#include "Legacy.h"

#include <array>
#include <regex>
#include <wil/registry.h>

#include <jffzLib/common/CloseApp.h>
#include <jffzLib/common/constants.h>
#include <jffzLib/common/json.h>
#include <jffzLib/common/process_path.h>
#include <jffzLib/common/SettingsFolder.h>

namespace fs = std::filesystem;

namespace
{
    constexpr wchar_t OldExeName[] = L"FancyZones.exe";
    constexpr wchar_t OldFolder[] = L"FancyZones";
    constexpr wchar_t OldPrefix[] = L"FancyZones_";

    // Only this app writes the file, so a PowerToys folder without it belongs to a real PowerToys.
    constexpr wchar_t FirstLaunchMarker[] = L"FancyZonesStandalone.first-launch";

    // Keeps the choice made in Task Manager, which Windows saves apart from the entry itself.
    bool MoveStartupEntry()
    {
        constexpr wchar_t RunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
        constexpr wchar_t ApprovedKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";

        const auto oldCommand = wil::reg::try_get_value_string(HKEY_CURRENT_USER, RunKey, L"FancyZones");
        if (!oldCommand || !oldCommand->contains(OldExeName))
        {
            return false;
        }

        const auto command = L"\"" + wil::GetModuleFileNameW<std::wstring>() + L"\"";
        if (FAILED(wil::reg::set_value_string_nothrow(HKEY_CURRENT_USER, RunKey, Constants::AppName, command.c_str())))
        {
            return false;
        }

        std::array<BYTE, 64> approved{};
        DWORD size = static_cast<DWORD>(approved.size());
        if (RegGetValueW(HKEY_CURRENT_USER, ApprovedKey, L"FancyZones", RRF_RT_REG_BINARY, nullptr, approved.data(), &size) == ERROR_SUCCESS)
        {
            RegSetKeyValueW(HKEY_CURRENT_USER, ApprovedKey, Constants::AppName, REG_BINARY, approved.data(), size);
            RegDeleteKeyValueW(HKEY_CURRENT_USER, ApprovedKey, L"FancyZones");
        }
        RegDeleteKeyValueW(HKEY_CURRENT_USER, RunKey, L"FancyZones");
        return true;
    }

    // Open windows remember their zones and original size in window properties.
    void RenameWindowProperties()
    {
        EnumWindows([](HWND window, LPARAM) -> BOOL {
            std::vector<std::pair<std::wstring, HANDLE>> properties;
            EnumPropsExW(window, [](HWND, LPWSTR name, HANDLE value, ULONG_PTR param) -> BOOL {
                if (!IS_INTRESOURCE(name) && wcsncmp(name, OldPrefix, wcslen(OldPrefix)) == 0)
                {
                    reinterpret_cast<std::vector<std::pair<std::wstring, HANDLE>>*>(param)->emplace_back(name, value);
                }
                return TRUE;
            }, reinterpret_cast<LPARAM>(&properties));

            for (const auto& [name, value] : properties)
            {
                // Those two belong to the app that set them.
                if (name != Legacy::ExcludeFromAppZoneHistoryProperty && name != Legacy::AppZoneHistoryKeyProperty &&
                    SetPropW(window, (L"jffz_" + name.substr(wcslen(OldPrefix))).c_str(), value))
                {
                    RemovePropW(window, name.c_str());
                }
            }
            return TRUE;
        }, 0);
    }

    void WriteFile(const fs::path& path, const std::string& text)
    {
        std::ofstream file(path, std::ios::binary);
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << text;
    }

    std::string ReadFile(const fs::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        file.exceptions(std::ios::badbit);
        return { std::istreambuf_iterator<char>(file), {} };
    }

    // {"name":"FancyZones","properties":{"fancyzones_shiftDrag":...}} to {"properties":{"jffz_shiftDrag":...}}
    std::string ConvertZoneSettings(const std::string& text)
    {
        constexpr std::wstring_view oldPrefix = L"fancyzones_";
        json::JsonObject properties;
        for (const auto& [key, value] : json::JsonObject::Parse(winrt::to_hstring(text)).GetNamedObject(L"properties"))
        {
            std::wstring name(key);
            if (name.starts_with(oldPrefix))
            {
                name.replace(0, oldPrefix.size(), L"jffz_");
            }
            properties.SetNamedValue(name, value);
        }

        json::JsonObject settings;
        settings.SetNamedValue(L"properties", properties);
        return winrt::to_string(settings.Stringify());
    }

    // The name saved for a layout that spans all monitors.
    std::string ConvertData(const std::string& text)
    {
        static const std::regex monitor(R"re(("monitor"\s*:\s*)"FancyZones")re");
        return std::regex_replace(text, monitor, R"re($1"jffz")re");
    }

    void ConvertZonesFolder(const fs::path& from, const fs::path& to)
    {
        // Made under another name first, so a failure halfway leaves the old settings in charge.
        const fs::path unfinished = to.wstring() + L".new";
        fs::remove_all(unfinished);
        fs::create_directories(unfinished);
        for (const auto& entry : fs::directory_iterator(from))
        {
            const auto name = entry.path().filename().wstring();
            if (!entry.is_regular_file() || entry.path().extension() != L".json" || name.starts_with(L"test-"))
            {
                continue;
            }

            const auto text = ReadFile(entry.path());
            WriteFile(unfinished / name, name == L"settings.json" ? ConvertZoneSettings(text) : ConvertData(text));
        }
        fs::rename(unfinished, to);
    }

    // The old file lists every PowerToys module under "enabled". Returns false for the new shape.
    bool ConvertAppSettings(const fs::path& from, const fs::path& to)
    {
        const auto old = json::from_file(from.wstring());
        if (!old || !json::has(*old, L"enabled"))
        {
            return false;
        }

        json::JsonObject settings;
        settings.SetNamedValue(L"enabled", json::value(old->GetNamedObject(L"enabled").GetNamedBoolean(L"FancyZones", true)));
        settings.SetNamedValue(L"startup", json::value(old->GetNamedBoolean(L"startup", true)));
        settings.SetNamedValue(L"theme", json::value(old->GetNamedString(L"theme", L"system")));
        settings.SetNamedValue(L"run_elevated", json::value(old->GetNamedBoolean(L"run_elevated", false)));
        const fs::path unfinished = to.wstring() + L".new";
        WriteFile(unfinished, winrt::to_string(settings.Stringify()));
        fs::rename(unfinished, to);
        return true;
    }
}

bool Legacy::CloseOldApp()
{
    // PowerToys uses the same window class, so the exe name decides.
    HWND window = nullptr;
    while ((window = FindWindowExW(nullptr, window, L"PToyTrayIconWindow", nullptr)) != nullptr)
    {
        if (_wcsicmp(fs::path(get_process_path(window)).filename().c_str(), OldExeName) == 0)
        {
            constexpr WPARAM CloseCommand = 40001;
            CloseApp(window, WM_COMMAND, CloseCommand);
            return true;
        }
    }
    return false;
}

bool Legacy::MoveSettings(const fs::path& root, const fs::path& powerToysFolder)
{
    const fs::path zones = root / L"jffz";
    const fs::path appSettings = root / L"settings.json";
    const fs::path backup = root / L"old-settings";

    const bool inRoot = fs::exists(root / FirstLaunchMarker);
    const fs::path source = inRoot ? root : powerToysFolder;
    if (!inRoot && (fs::exists(zones) || fs::exists(appSettings) || !fs::exists(source / FirstLaunchMarker)))
    {
        return false;
    }

    fs::create_directories(backup);
    if (fs::exists(source / L"settings.json") && !fs::exists(backup / L"settings.json"))
    {
        fs::copy_file(source / L"settings.json", backup / L"settings.json");
    }
    if (fs::exists(source / OldFolder) && !fs::exists(zones))
    {
        ConvertZonesFolder(source / OldFolder, zones);
    }
    ConvertAppSettings(source / L"settings.json", appSettings);

    if (!inRoot)
    {
        if (fs::exists(source / L"settings-placement.json"))
        {
            fs::copy_file(source / L"settings-placement.json", root / L"settings-placement.json", fs::copy_options::skip_existing);
        }
        return true;
    }

    // From here on the new files are complete, and what is left of the old ones goes.
    if (fs::exists(root / OldFolder))
    {
        fs::remove_all(backup / OldFolder);
        fs::rename(root / OldFolder, backup / OldFolder);
    }
    for (const auto* name : { L"RunnerLogs", L"Settings", L"etw", L"UpdateState.json", L"last_version_run.json", L"log_settings.json", L"settings-telemetry.json", L"language.json" })
    {
        std::error_code ignored;
        fs::remove_all(root / name, ignored);
    }
    fs::remove(root / FirstLaunchMarker);
    return true;
}

std::wstring Legacy::Upgrade()
{
    std::wstring done;
    if (CloseOldApp())
    {
        done += L"Closed FancyZones.exe. ";
    }

    const fs::path root = SettingsFolder::Root();
    if (MoveSettings(root, root.parent_path() / L"Microsoft" / L"PowerToys"))
    {
        RenameWindowProperties();
        done += L"Moved the settings of an older version. ";
    }

    if (MoveStartupEntry())
    {
        done += L"Moved the startup entry. ";
    }
    return done;
}
