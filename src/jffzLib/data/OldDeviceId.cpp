#include "pch.h"
#include "OldDeviceId.h"

#include <sstream>

#include <jffzLib/util.h>

std::optional<OldDeviceId> OldDeviceId::ParseDeviceId(const std::wstring& str)
{
    OldDeviceId data;

    std::wstring temp;
    std::wstringstream wss(str);

    /*
    Important fix for device info that contains a '_' in the name:
    1. first search for '#'
    2. Then split the remaining string by '_'
    */

    // Step 1: parse the name until the #, then to the '_'
    if (str.find(L'#') != std::string::npos)
    {
        std::getline(wss, temp, L'#');

        data.deviceName = temp;

        if (!std::getline(wss, temp, L'_'))
        {
            return std::nullopt;
        }

        data.deviceName += L"#" + temp;
    }
    else if (std::getline(wss, temp, L'_') && !temp.empty())
    {
        data.deviceName = temp;
    }
    else
    {
        return std::nullopt;
    }

    // Step 2: parse the rest of the id
    std::vector<std::wstring> parts;
    while (std::getline(wss, temp, L'_'))
    {
        parts.push_back(temp);
    }

    if (parts.size() != 3 && parts.size() != 4)
    {
        return std::nullopt;
    }

    /*
    Refer to jffzUtils::GenerateUniqueId parts contain:
    1. monitor id [string]
    2. width of device [int]
    3. height of device [int]
    4. virtual desktop id (GUID) [string]
    */
    try
    {
        for (const auto& c : parts[0])
        {
            std::ignore = std::stoi(std::wstring(&c));
        }

        for (const auto& c : parts[1])
        {
            std::ignore = std::stoi(std::wstring(&c));
        }

        data.width = std::stoi(parts[0]);
        data.height = std::stoi(parts[1]);
    }
    catch (const std::exception&)
    {
        return std::nullopt;
    }

    if (!SUCCEEDED(CLSIDFromString(parts[2].c_str(), &data.virtualDesktopId)))
    {
        return std::nullopt;
    }

    if (parts.size() == 4)
    {
        data.monitorId = parts[3]; //could be empty
    }

    return data;
}

bool OldDeviceId::IsValidDeviceId(const std::wstring& str)
{
    std::wstring monitorName;
    std::wstring temp;
    std::vector<std::wstring> parts;
    std::wstringstream wss(str);

    /*
    Important fix for device info that contains a '_' in the name:
    1. first search for '#'
    2. Then split the remaining string by '_'
    */

    // Step 1: parse the name until the #, then to the '_'
    if (str.find(L'#') != std::string::npos)
    {
        std::getline(wss, temp, L'#');

        monitorName = temp;

        if (!std::getline(wss, temp, L'_'))
        {
            return false;
        }

        monitorName += L"#" + temp;
        parts.push_back(monitorName);
    }

    // Step 2: parse the rest of the id
    while (std::getline(wss, temp, L'_'))
    {
        parts.push_back(temp);
    }

    if (parts.size() != 4)
    {
        return false;
    }

    /*
    Refer to jffzUtils::GenerateUniqueId parts contain:
    1. monitor id [string]
    2. width of device [int]
    3. height of device [int]
    4. virtual desktop id (GUID) [string]
    */
    try
    {
        //check if resolution contain only digits
        for (const auto& c : parts[1])
        {
            std::ignore = std::stoi(std::wstring(&c));
        }
        for (const auto& c : parts[2])
        {
            std::ignore = std::stoi(std::wstring(&c));
        }
    }
    catch (const std::exception&)
    {
        return false;
    }

    if (!jffzUtils::IsValidGuid(parts[3]) || parts[0].empty())
    {
        return false;
    }

    return true;
}
