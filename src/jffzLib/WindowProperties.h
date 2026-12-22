#pragma once

#include <optional>

#include <jffzLib/Zone.h>

// Zoned window properties are not localized.
namespace ZonedWindowProperties
{
    const wchar_t PropertyRestoreSizeID[] = L"jffz_RestoreSize";
    const wchar_t PropertyRestoreOriginID[] = L"jffz_RestoreOrigin";
    const wchar_t PropertyCornerPreference[] = L"jffz_CornerPreference";
    const wchar_t PropertyMovedOnOpening[] = L"jffz_MovedOnOpening";
    const wchar_t PropertyExcludeFromAppZoneHistory[] = L"jffz_ExcludeFromAppZoneHistory";
    // Global atom naming a per-window history key; app zone history is keyed by EXE path + key.
    const wchar_t PropertyAppZoneHistoryKey[] = L"jffz_AppZoneHistoryKey";

    const wchar_t MultiMonitorName[] = L"jffz";
    const wchar_t MultiMonitorInstance[] = L"MultiMonitorDevice";
}

namespace jffzWindowProperties
{
    bool StampZoneIndexProperty(HWND window, const ZoneIndexSet& zoneSet);
    void RemoveZoneIndexProperty(HWND window);
    ZoneIndexSet RetrieveZoneIndexProperty(HWND window);

    void StampMovedOnOpeningProperty(HWND window);
    bool RetrieveMovedOnOpeningProperty(HWND window);
    bool IsExcludedFromAppZoneHistory(HWND window);

    std::optional<size_t> GetTabSortKeyWithinZone(HWND window);
    void SetTabSortKeyWithinZone(HWND window, std::optional<size_t> tabSortKeyWithinZone);
}
