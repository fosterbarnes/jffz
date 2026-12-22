#include "pch.h"
#include "SettingsValues.h"

SettingsValues::SettingsValues(const json::JsonObject& settings) :
    m_properties(settings.GetNamedObject(L"properties", json::JsonObject{}))
{
}

std::optional<json::JsonValue> SettingsValues::Find(std::wstring_view name, json::JsonValueType type) const
{
    if (!json::has(m_properties, name) || !json::has(m_properties.GetNamedObject(name), L"value", type))
    {
        return std::nullopt;
    }

    return m_properties.GetNamedObject(name).GetNamedValue(L"value");
}

std::optional<bool> SettingsValues::get_bool_value(std::wstring_view name) const
{
    const auto value = Find(name, json::JsonValueType::Boolean);
    return value ? std::optional(value->GetBoolean()) : std::nullopt;
}

std::optional<int> SettingsValues::get_int_value(std::wstring_view name) const
{
    const auto value = Find(name, json::JsonValueType::Number);
    return value ? std::optional(static_cast<int>(value->GetNumber())) : std::nullopt;
}

std::optional<std::wstring> SettingsValues::get_string_value(std::wstring_view name) const
{
    const auto value = Find(name, json::JsonValueType::String);
    return value ? std::optional(std::wstring(value->GetString())) : std::nullopt;
}

std::optional<Hotkey> SettingsValues::get_hotkey_value(std::wstring_view name) const
{
    const auto value = Find(name, json::JsonValueType::Object);
    return value ? std::optional(Hotkey::from_json(value->GetObjectW())) : std::nullopt;
}

Hotkey Hotkey::from_json(const json::JsonObject& json)
{
    return {
        json.GetNamedBoolean(L"win", false),
        json.GetNamedBoolean(L"ctrl", false),
        json.GetNamedBoolean(L"alt", false),
        json.GetNamedBoolean(L"shift", false),
        static_cast<UINT>(json.GetNamedNumber(L"code", 0)),
    };
}
