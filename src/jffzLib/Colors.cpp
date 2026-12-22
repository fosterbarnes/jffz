#include "pch.h"
#include "Colors.h"

#include <winrt/Windows.UI.ViewManagement.h>

#include <jffzLib/Settings.h>
#include <jffzLib/util.h>

namespace Colors
{
    COLORREF currentAccentColor;
    COLORREF currentBackgroundColor;

    bool GetSystemTheme() noexcept
    {
        winrt::Windows::UI::ViewManagement::UISettings settings;
        auto accentValue = settings.GetColorValue(winrt::Windows::UI::ViewManagement::UIColorType::Accent);
        auto accentColor = RGB(accentValue.R, accentValue.G, accentValue.B);

        auto backgroundValue = settings.GetColorValue(winrt::Windows::UI::ViewManagement::UIColorType::Background);
        auto backgroundColor = RGB(backgroundValue.R, backgroundValue.G, backgroundValue.B);

        if (currentAccentColor != accentColor || currentBackgroundColor != backgroundColor)
        {
            currentAccentColor = accentColor;
            currentBackgroundColor = backgroundColor;
            return true;
        }

        return false;
    }

    ZoneColors GetZoneColors() noexcept
    {
        if (jffzSettings::settings().systemTheme)
        {
            GetSystemTheme();
            auto numberColor = currentBackgroundColor == RGB(0, 0, 0) ? RGB(255, 255, 255) : RGB(0, 0, 0);

            return ZoneColors{
                .primaryColor = currentBackgroundColor,
                .borderColor = currentAccentColor,
                .highlightColor = currentAccentColor,
                .numberColor = numberColor,
                .highlightOpacity = jffzSettings::settings().zoneHighlightOpacity
            };
        }
        else
        {
            return ZoneColors{
                .primaryColor = jffzUtils::HexToRGB(jffzSettings::settings().zoneColor),
                .borderColor = jffzUtils::HexToRGB(jffzSettings::settings().zoneBorderColor),
                .highlightColor = jffzUtils::HexToRGB(jffzSettings::settings().zoneHighlightColor),
                .numberColor = jffzUtils::HexToRGB(jffzSettings::settings().zoneNumberColor),
                .highlightOpacity = jffzSettings::settings().zoneHighlightOpacity
            };
        }
    }
}
