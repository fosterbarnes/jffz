#pragma once

#include <optional>
#include <string>
#include <windows.h>

#include <jffzLib/common/json.h>

// A keyboard shortcut as saved by Settings: modifiers plus a virtual key code.
class Hotkey
{
public:
    static Hotkey from_json(const json::JsonObject& json);
    static Hotkey from_settings(bool win, bool ctrl, bool alt, bool shift, UINT code) { return { win, ctrl, alt, shift, code }; }

    UINT get_code() const { return m_code; }
    bool win_pressed() const { return m_win; }
    bool ctrl_pressed() const { return m_ctrl; }
    bool alt_pressed() const { return m_alt; }
    bool shift_pressed() const { return m_shift; }

    // For RegisterHotKey.
    UINT get_modifiers() const
    {
        return (m_win ? MOD_WIN : 0) | (m_ctrl ? MOD_CONTROL : 0) | (m_alt ? MOD_ALT : 0) | (m_shift ? MOD_SHIFT : 0) | MOD_NOREPEAT;
    }

    bool operator==(const Hotkey&) const = default;

private:
    Hotkey(bool win, bool ctrl, bool alt, bool shift, UINT code) :
        m_win(win), m_ctrl(ctrl), m_alt(alt), m_shift(shift), m_code(code) {}

    bool m_win;
    bool m_ctrl;
    bool m_alt;
    bool m_shift;
    UINT m_code;
};

// Reads {"properties":{"<name>":{"value":...}}}, the shape of jffz\settings.json.
// A missing property or one of the wrong type gives nullopt.
class SettingsValues
{
public:
    explicit SettingsValues(const json::JsonObject& settings);

    std::optional<bool> get_bool_value(std::wstring_view name) const;
    std::optional<int> get_int_value(std::wstring_view name) const;
    std::optional<std::wstring> get_string_value(std::wstring_view name) const;
    std::optional<Hotkey> get_hotkey_value(std::wstring_view name) const;

private:
    std::optional<json::JsonValue> Find(std::wstring_view name, json::JsonValueType type) const;

    json::JsonObject m_properties;
};
