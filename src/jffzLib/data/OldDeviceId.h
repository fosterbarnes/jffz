#pragma once

#include <optional>
#include <string>

// The "device-id" text that older layout and history files use for a monitor:
// <device name>_<width>_<height>_<virtual desktop id>[_<monitor id>]
struct OldDeviceId
{
    std::wstring deviceName = L"FallbackDevice";
    int width{};
    int height{};
    GUID virtualDesktopId{};
    std::wstring monitorId;

    static std::optional<OldDeviceId> ParseDeviceId(const std::wstring& str);
    static bool IsValidDeviceId(const std::wstring& str);

    bool operator==(const OldDeviceId&) const = default;
};
