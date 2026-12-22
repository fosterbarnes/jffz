#include "pch.h"
#include <filesystem>
#include <fstream>

#include <jffzLib/Settings.h>
#include <jffzLib/jffz.h>
#include <jffzLib/common/SettingsFolder.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace jffzUnitTests
{
    void compareHotkeyObjects(const Hotkey& expected, const Hotkey& actual)
    {
        Assert::AreEqual(expected.alt_pressed(), actual.alt_pressed());
        Assert::AreEqual(expected.ctrl_pressed(), actual.ctrl_pressed());
        Assert::AreEqual(expected.shift_pressed(), actual.shift_pressed());
        Assert::AreEqual(expected.win_pressed(), actual.win_pressed());

        Assert::AreEqual(expected.get_code(), actual.get_code());
        Assert::AreEqual(expected.get_modifiers(), actual.get_modifiers());
    }

    void compareSettings(const Settings& expected, const Settings& actual)
    {
        Assert::AreEqual(expected.shiftDrag, actual.shiftDrag);
        Assert::AreEqual(expected.mouseSwitch, actual.mouseSwitch);
        Assert::AreEqual(expected.displayOrWorkAreaChange_moveWindows, actual.displayOrWorkAreaChange_moveWindows);
        Assert::AreEqual(expected.zoneSetChange_flashZones, actual.zoneSetChange_flashZones);
        Assert::AreEqual(expected.zoneSetChange_moveWindows, actual.zoneSetChange_moveWindows);
        Assert::AreEqual(expected.overrideSnapHotkeys, actual.overrideSnapHotkeys);
        Assert::AreEqual(expected.moveWindowAcrossMonitors, actual.moveWindowAcrossMonitors);
        Assert::AreEqual(expected.moveWindowsBasedOnPosition, actual.moveWindowsBasedOnPosition);
        Assert::AreEqual(expected.appLastZone_moveWindows, actual.appLastZone_moveWindows);
        Assert::AreEqual(expected.openWindowOnActiveMonitor, actual.openWindowOnActiveMonitor);
        Assert::AreEqual(expected.restoreSize, actual.restoreSize);
        Assert::AreEqual(expected.use_cursorpos_editor_startupscreen, actual.use_cursorpos_editor_startupscreen);
        Assert::AreEqual(expected.showZonesOnAllMonitors, actual.showZonesOnAllMonitors);
        Assert::AreEqual(expected.spanZonesAcrossMonitors, actual.spanZonesAcrossMonitors);
        Assert::AreEqual(expected.makeDraggedWindowTransparent, actual.makeDraggedWindowTransparent);
        Assert::AreEqual(expected.windowSwitching, actual.windowSwitching);
        Assert::AreEqual(expected.monitorRotation, actual.monitorRotation);
        Assert::AreEqual(expected.zoneColor.c_str(), actual.zoneColor.c_str());
        Assert::AreEqual(expected.zoneBorderColor.c_str(), actual.zoneBorderColor.c_str());
        Assert::AreEqual(expected.zoneHighlightColor.c_str(), actual.zoneHighlightColor.c_str());
        Assert::AreEqual(expected.zoneHighlightOpacity, actual.zoneHighlightOpacity);
        Assert::AreEqual(expected.excludedApps.c_str(), actual.excludedApps.c_str());
        Assert::AreEqual(expected.excludedAppsArray.size(), actual.excludedAppsArray.size());
        for (int i = 0; i < expected.excludedAppsArray.size(); i++)
        {
            Assert::AreEqual(expected.excludedAppsArray[i].c_str(), actual.excludedAppsArray[i].c_str());
        }

        compareHotkeyObjects(expected.editorHotkey, actual.editorHotkey);
        compareHotkeyObjects(expected.nextTabHotkey, actual.nextTabHotkey);
        compareHotkeyObjects(expected.prevTabHotkey, actual.prevTabHotkey);
        compareHotkeyObjects(expected.monitorRotationHotkey, actual.monitorRotationHotkey);
    }

    // The file Settings writes: {"properties":{"<name>":{"value":...}}}
    json::JsonObject SettingsJson(const Settings& settings)
    {
        json::JsonObject properties;
        const auto add = [&](const wchar_t* name, const auto& value) {
            json::JsonObject property;
            if constexpr (std::is_same_v<std::decay_t<decltype(value)>, Hotkey>)
            {
                json::JsonObject hotkey;
                hotkey.SetNamedValue(L"win", json::value(value.win_pressed()));
                hotkey.SetNamedValue(L"ctrl", json::value(value.ctrl_pressed()));
                hotkey.SetNamedValue(L"alt", json::value(value.alt_pressed()));
                hotkey.SetNamedValue(L"shift", json::value(value.shift_pressed()));
                hotkey.SetNamedValue(L"code", json::value(value.get_code()));
                property.SetNamedValue(L"value", hotkey);
            }
            else
            {
                property.SetNamedValue(L"value", json::value(value));
            }
            properties.SetNamedValue(name, property);
        };

        add(L"jffz_shiftDrag", settings.shiftDrag);
        add(L"jffz_mouseSwitch", settings.mouseSwitch);
        add(L"jffz_displayOrWorkAreaChange_moveWindows", settings.displayOrWorkAreaChange_moveWindows);
        add(L"jffz_zoneSetChange_moveWindows", settings.zoneSetChange_moveWindows);
        add(L"jffz_overrideSnapHotkeys", settings.overrideSnapHotkeys);
        add(L"jffz_moveWindowAcrossMonitors", settings.moveWindowAcrossMonitors);
        add(L"jffz_moveWindowsBasedOnPosition", settings.moveWindowsBasedOnPosition);
        add(L"jffz_appLastZone_moveWindows", settings.appLastZone_moveWindows);
        add(L"jffz_openWindowOnActiveMonitor", settings.openWindowOnActiveMonitor);
        add(L"jffz_restoreSize", settings.restoreSize);
        add(L"jffz_show_on_all_monitors", settings.showZonesOnAllMonitors);
        add(L"jffz_span_zones_across_monitors", settings.spanZonesAcrossMonitors);
        add(L"jffz_makeDraggedWindowTransparent", settings.makeDraggedWindowTransparent);
        add(L"jffz_zoneColor", settings.zoneColor);
        add(L"jffz_zoneBorderColor", settings.zoneBorderColor);
        add(L"jffz_zoneHighlightColor", settings.zoneHighlightColor);
        add(L"jffz_highlight_opacity", settings.zoneHighlightOpacity);
        add(L"jffz_editor_hotkey", settings.editorHotkey);
        add(L"jffz_windowSwitching", settings.windowSwitching);
        add(L"jffz_nextTab_hotkey", settings.nextTabHotkey);
        add(L"jffz_prevTab_hotkey", settings.prevTabHotkey);
        add(L"jffz_monitorRotation", settings.monitorRotation);
        add(L"jffz_monitorRotation_hotkey", settings.monitorRotationHotkey);
        add(L"jffz_excluded_apps", settings.excludedApps);
        add(L"use_cursorpos_editor_startupscreen", settings.use_cursorpos_editor_startupscreen);

        json::JsonObject file;
        file.SetNamedValue(L"properties", properties);
        return file;
    }

    TEST_CLASS (jffzSettingsUnitTest)
    {
        const Settings m_defaultSettings;

        TEST_METHOD_INITIALIZE(Init)
        {
            // reset to defaults
            json::to_file(jffzSettings::GetSettingsFileName(), SettingsJson(m_defaultSettings));
            jffzSettings::instance().LoadSettings();
        }

        TEST_METHOD_CLEANUP(Cleanup)
        {
            std::filesystem::remove(jffzSettings::GetSettingsFileName());
        }

        TEST_METHOD (Parse)
        {
            //prepare data
            const Settings expected{
                .excludedApps = L"app\r\napp1\r\napp2\r\nanother app",
                .excludedAppsArray = { L"APP", L"APP1", L"APP2", L"ANOTHER APP" },
            };

            json::to_file(jffzSettings::GetSettingsFileName(), SettingsJson(expected));

            jffzSettings::instance().LoadSettings();
            auto actual = jffzSettings::settings();
            compareSettings(expected, actual);
        }

        TEST_METHOD (ParseInvalid)
        {
            json::to_file(jffzSettings::GetSettingsFileName(), json::JsonObject::Parse(LR"({"properties":{"non_jffz_value":{"value":false}}})"));

            jffzSettings::instance().LoadSettings();
            auto actual = jffzSettings::settings();
            compareSettings(m_defaultSettings, actual);
        }

        TEST_METHOD (ParseEmpty)
        {
            jffzSettings::instance().LoadSettings();
            auto actual = jffzSettings::settings();
            compareSettings(m_defaultSettings, actual);
        }
    };

    TEST_CLASS (MonitorRotationUnitTest)
    {
        TEST_METHOD (RotatedMonitorIndexWrapsInBothDirections)
        {
            Assert::AreEqual<size_t>(1, MonitorRotation::GetRotatedMonitorIndex(0, 3, false));
            Assert::AreEqual<size_t>(0, MonitorRotation::GetRotatedMonitorIndex(2, 3, false));
            Assert::AreEqual<size_t>(2, MonitorRotation::GetRotatedMonitorIndex(0, 3, true));
            Assert::AreEqual<size_t>(1, MonitorRotation::GetRotatedMonitorIndex(2, 3, true));
        }

        TEST_METHOD (MapsRectBetweenDifferentAndNegativeWorkAreas)
        {
            const RECT sourceWorkArea{ -1920, 0, 0, 1080 };
            const RECT targetWorkArea{ 0, -200, 2560, 1240 };
            const RECT sourceRect{ -1440, 270, -480, 810 };

            const auto mapped = MonitorRotation::MapRectBetweenMonitorWorkAreas(sourceRect, sourceWorkArea, targetWorkArea);

            Assert::AreEqual<LONG>(640, mapped.left);
            Assert::AreEqual<LONG>(160, mapped.top);
            Assert::AreEqual<LONG>(1920, mapped.right);
            Assert::AreEqual<LONG>(880, mapped.bottom);
        }

        TEST_METHOD (ScaleCoordinateHandlesEmptySourceDimension)
        {
            Assert::AreEqual<LONG>(42, MonitorRotation::ScaleCoordinate(10, 0, 0, 42, 100));
        }

        TEST_METHOD (ModifierReleaseDoesNotLeaveKeyPressed)
        {
            MonitorRotation::KeyState state;

            for (const auto key : { VK_LCONTROL, VK_RCONTROL, VK_LSHIFT, VK_RSHIFT, VK_LWIN, VK_RWIN })
            {
                state.Update(key, true);
                Assert::IsTrue(state.IsDown(key));
                state.Update(key, false);
                Assert::IsFalse(state.IsDown(key));
            }
        }

        TEST_METHOD (ModifierStateKeepsOtherSidePressed)
        {
            MonitorRotation::KeyState state;
            state.Update(VK_LCONTROL, true);
            state.Update(VK_RCONTROL, true);
            state.Update(VK_LCONTROL, false);

            Assert::IsTrue(state.IsAnyDown({ VK_LCONTROL, VK_RCONTROL }));

            state.Update(VK_RCONTROL, false);
            Assert::IsFalse(state.IsAnyDown({ VK_LCONTROL, VK_RCONTROL }));
        }

        TEST_METHOD (ConsumedKeyReleaseIsReportedOnce)
        {
            MonitorRotation::KeyState state;

            Assert::IsTrue(state.Consume(VK_LEFT));
            Assert::IsFalse(state.Consume(VK_LEFT));
            Assert::IsTrue(state.ReleaseWasConsumed(VK_LEFT));
            Assert::IsFalse(state.ReleaseWasConsumed(VK_LEFT));
        }

        TEST_METHOD (ResetClearsPressedAndConsumedKeys)
        {
            MonitorRotation::KeyState state;
            state.Update(VK_LCONTROL, true);
            state.Consume(VK_RIGHT);

            state.Reset();

            Assert::IsFalse(state.IsDown(VK_LCONTROL));
            Assert::IsFalse(state.ReleaseWasConsumed(VK_RIGHT));
        }
    };
}
