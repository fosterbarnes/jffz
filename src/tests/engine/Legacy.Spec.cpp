#include "pch.h"

#include <filesystem>
#include <fstream>

#include <jffzLib/common/json.h>
#include <jffzLib/common/SettingsFolder.h>
#include <jffzLib/Legacy.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
namespace fs = std::filesystem;

namespace jffzUnitTests
{
    TEST_CLASS (LegacySettingsUnitTests)
    {
        const fs::path m_folder = fs::path(SettingsFolder::Root()) / L"legacy";
        const fs::path m_root = m_folder / L"JustFuckingFancyZones";
        const fs::path m_powerToys = m_folder / L"PowerToys";

        static void Write(const fs::path& path, const char* text)
        {
            fs::create_directories(path.parent_path());
            std::ofstream(path, std::ios::binary) << text;
        }

        static void WriteOldSettings(const fs::path& folder)
        {
            Write(folder / L"FancyZonesStandalone.first-launch", "");
            Write(folder / L"settings.json", R"({"startup":false,"enabled":{"FancyZones":false,"Awake":true},"theme":"dark","run_elevated":true})");
            Write(folder / L"settings-placement.json", "{}");
            Write(folder / L"UpdateState.json", "{}");
            Write(folder / L"RunnerLogs" / L"runner.log", "");
            Write(folder / L"FancyZones" / L"settings.json", R"({"name":"FancyZones","version":"1.0","properties":{"fancyzones_shiftDrag":{"value":false},"use_cursorpos_editor_startupscreen":{"value":false}}})");
            Write(folder / L"FancyZones" / L"applied-layouts.json", R"({"applied-layouts":[{"device":{"monitor": "FancyZones","monitor-instance":"MultiMonitorDevice"}},{"device":{"monitor":"SAM7103"}}]})");
            Write(folder / L"FancyZones" / L"custom-layouts.json", R"({"custom-layouts":[{"name":"My FancyZones layout"}]})");
            Write(folder / L"FancyZones" / L"test-applied-layouts.json", "{}");
        }

        static json::JsonObject Read(const fs::path& path)
        {
            const auto file = json::from_file(path.wstring());
            Assert::IsTrue(file.has_value(), path.c_str());
            return *file;
        }

        void CheckNewSettings() const
        {
            const auto app = Read(m_root / L"settings.json");
            Assert::IsFalse(app.GetNamedBoolean(L"enabled"));
            Assert::IsFalse(app.GetNamedBoolean(L"startup"));
            Assert::IsTrue(app.GetNamedBoolean(L"run_elevated"));
            Assert::AreEqual(L"dark", app.GetNamedString(L"theme").c_str());

            const auto properties = Read(m_root / L"jffz" / L"settings.json").GetNamedObject(L"properties");
            Assert::AreEqual(2u, properties.Size());
            Assert::IsFalse(properties.GetNamedObject(L"jffz_shiftDrag").GetNamedBoolean(L"value"));
            Assert::IsFalse(properties.GetNamedObject(L"use_cursorpos_editor_startupscreen").GetNamedBoolean(L"value"));

            const auto layouts = Read(m_root / L"jffz" / L"applied-layouts.json").GetNamedArray(L"applied-layouts");
            Assert::AreEqual(L"jffz", layouts.GetObjectAt(0).GetNamedObject(L"device").GetNamedString(L"monitor").c_str());
            Assert::AreEqual(L"SAM7103", layouts.GetObjectAt(1).GetNamedObject(L"device").GetNamedString(L"monitor").c_str());

            const auto custom = Read(m_root / L"jffz" / L"custom-layouts.json").GetNamedArray(L"custom-layouts");
            Assert::AreEqual(L"My FancyZones layout", custom.GetObjectAt(0).GetNamedString(L"name").c_str());
            Assert::IsFalse(fs::exists(m_root / L"jffz" / L"test-applied-layouts.json"));
            Assert::IsTrue(fs::exists(m_root / L"settings-placement.json"));
            Assert::IsTrue(fs::exists(m_root / L"old-settings" / L"settings.json"));
        }

        TEST_METHOD_INITIALIZE(Init)
        {
            fs::remove_all(m_folder);
            fs::create_directories(m_root);
        }

        TEST_METHOD_CLEANUP(CleanUp)
        {
            fs::remove_all(m_folder);
        }

        TEST_METHOD (MovesSettingsOfAnOlderVersion)
        {
            WriteOldSettings(m_root);

            Assert::IsTrue(Legacy::MoveSettings(m_root, m_powerToys));

            CheckNewSettings();
            Assert::IsFalse(fs::exists(m_root / L"FancyZones"));
            Assert::IsFalse(fs::exists(m_root / L"RunnerLogs"));
            Assert::IsFalse(fs::exists(m_root / L"UpdateState.json"));
            Assert::IsTrue(fs::exists(m_root / L"old-settings" / L"FancyZones" / L"custom-layouts.json"));
            Assert::IsFalse(Legacy::MoveSettings(m_root, m_powerToys));
        }

        TEST_METHOD (CopiesSettingsFromThePowerToysFolder)
        {
            WriteOldSettings(m_powerToys);

            Assert::IsTrue(Legacy::MoveSettings(m_root, m_powerToys));

            CheckNewSettings();
            Assert::IsTrue(fs::exists(m_powerToys / L"FancyZones" / L"applied-layouts.json"));
            Assert::IsFalse(Legacy::MoveSettings(m_root, m_powerToys));
        }

        TEST_METHOD (LeavesARealPowerToysAlone)
        {
            WriteOldSettings(m_powerToys);
            fs::remove(m_powerToys / L"FancyZonesStandalone.first-launch");

            Assert::IsFalse(Legacy::MoveSettings(m_root, m_powerToys));
            Assert::IsTrue(fs::is_empty(m_root));
        }

        TEST_METHOD (NewSettingsWinOverThePowerToysFolder)
        {
            WriteOldSettings(m_powerToys);
            Write(m_root / L"settings.json", R"({"enabled":true})");

            Assert::IsFalse(Legacy::MoveSettings(m_root, m_powerToys));
            Assert::IsTrue(Read(m_root / L"settings.json").GetNamedBoolean(L"enabled"));
        }

        TEST_METHOD (FinishesAnInterruptedMove)
        {
            WriteOldSettings(m_root);
            Write(m_root / L"jffz.new" / L"settings.json", "half writ");

            Assert::IsTrue(Legacy::MoveSettings(m_root, m_powerToys));

            CheckNewSettings();
            Assert::IsFalse(fs::exists(m_root / L"jffz.new"));
        }

        TEST_METHOD (ABrokenFileKeepsTheOldSettings)
        {
            WriteOldSettings(m_root);
            Write(m_root / L"FancyZones" / L"settings.json", "not json");

            Assert::ExpectException<winrt::hresult_error>([&] { Legacy::MoveSettings(m_root, m_powerToys); });

            Assert::IsTrue(fs::exists(m_root / L"FancyZones" / L"custom-layouts.json"));
            Assert::IsFalse(fs::exists(m_root / L"jffz"));
        }
    };
}
