#pragma once

#include <jffzLib/DataTypes.h>
#include <jffzLib/util.h>

namespace MonitorUtils
{
    namespace Display
    {
        std::pair<bool, std::vector<jffzDataTypes::MonitorId>> GetDisplays();
        jffzDataTypes::DeviceId SplitDisplayDeviceId(const std::wstring& str) noexcept;
        jffzDataTypes::DeviceId ConvertObsoleteDeviceId(const std::wstring& str) noexcept;
    }

    namespace WMI
    {
        std::vector<jffzDataTypes::MonitorId> GetHardwareMonitorIds();
        jffzDataTypes::DeviceId SplitWMIDeviceId(const std::wstring& str) noexcept;
    }

    std::vector<jffzDataTypes::MonitorId> IdentifyMonitors() noexcept;
    void OpenWindowOnActiveMonitor(HWND window, HMONITOR monitor) noexcept;

    jffzUtils::Rect GetWorkAreaRect(HMONITOR monitor);
};
