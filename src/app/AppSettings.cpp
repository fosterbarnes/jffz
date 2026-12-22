#include "pch.h"
#include "AppSettings.h"

#include <filesystem>

#include <jffzLib/common/json.h>
#include <jffzLib/common/SettingsFolder.h>

std::wstring AppSettings::FileName()
{
    return SettingsFolder::Root() + L"\\settings.json";
}

bool AppSettings::Exists()
{
    return std::filesystem::exists(FileName());
}

void AppSettings::Load()
{
    const auto file = json::from_file(FileName());
    if (!file)
    {
        return;
    }

    const auto load = [&](const wchar_t* name, bool& value) {
        if (json::has(*file, name, json::JsonValueType::Boolean))
        {
            value = file->GetNamedBoolean(name);
        }
    };
    load(L"enabled", enabled);
    load(L"startup", startup);
    load(L"run_elevated", runElevated);
    if (json::has(*file, L"theme", json::JsonValueType::String))
    {
        theme = file->GetNamedString(L"theme");
    }
}

void AppSettings::Save() const
{
    json::JsonObject file;
    file.SetNamedValue(L"enabled", json::value(enabled));
    file.SetNamedValue(L"startup", json::value(startup));
    file.SetNamedValue(L"theme", json::value(theme));
    file.SetNamedValue(L"run_elevated", json::value(runElevated));
    json::to_file(FileName(), file);
}
