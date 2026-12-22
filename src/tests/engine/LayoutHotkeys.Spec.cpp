#include "pch.h"
#include <filesystem>

#include <jffzLib/data/AppliedLayouts.h>
#include <jffzLib/data/CustomLayouts.h>
#include <jffzLib/data/LayoutHotkeys.h>
#include <jffzLib/data/LayoutTemplates.h>
#include <jffzLib/util.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace jffzUnitTests
{
    TEST_CLASS (LayoutHotkeysUnitTests)
    {

        TEST_METHOD_INITIALIZE(Init)
        {

            std::filesystem::remove(LayoutHotkeys::LayoutHotkeysFileName());
            LayoutHotkeys::instance().LoadData(); // reset
        }

        TEST_METHOD_CLEANUP(CleanUp)
        {
            // Move...FromZonesSettings creates all of these files, clean up
            std::filesystem::remove(AppliedLayouts::AppliedLayoutsFileName());
            std::filesystem::remove(CustomLayouts::CustomLayoutsFileName());
            std::filesystem::remove(LayoutHotkeys::LayoutHotkeysFileName());
            std::filesystem::remove(LayoutTemplates::LayoutTemplatesFileName());
        }

        TEST_METHOD (LayoutHotkeysParse)
        {
            // prepare
            json::JsonObject root{};
            json::JsonArray keysArray{};

            {
                json::JsonObject keyJson{};
                keyJson.SetNamedValue(NonLocalizable::LayoutHotkeysIds::LayoutUuidID, json::value(L"{33A2B101-06E0-437B-A61E-CDBECF502906}"));
                keyJson.SetNamedValue(NonLocalizable::LayoutHotkeysIds::KeyID, json::value(1));

                keysArray.Append(keyJson);
            }
            {
                json::JsonObject keyJson{};
                keyJson.SetNamedValue(NonLocalizable::LayoutHotkeysIds::LayoutUuidID, json::value(L"{33A2B101-06E0-437B-A61E-CDBECF502907}"));
                keyJson.SetNamedValue(NonLocalizable::LayoutHotkeysIds::KeyID, json::value(2));

                keysArray.Append(keyJson);
            }

            root.SetNamedValue(NonLocalizable::LayoutHotkeysIds::LayoutHotkeysArrayID, keysArray);
            json::to_file(LayoutHotkeys::LayoutHotkeysFileName(), root);

            // test
            LayoutHotkeys::instance().LoadData();
            Assert::AreEqual((size_t)2, LayoutHotkeys::instance().GetHotkeysCount());
            Assert::AreEqual(L"{33A2B101-06E0-437B-A61E-CDBECF502906}", jffzUtils::GuidToString(LayoutHotkeys::instance().GetLayoutId(1).value()).value().c_str());
            Assert::AreEqual(L"{33A2B101-06E0-437B-A61E-CDBECF502907}", jffzUtils::GuidToString(LayoutHotkeys::instance().GetLayoutId(2).value()).value().c_str());
        }

        TEST_METHOD (LayoutHotkeysParseEmpty)
        {
            // prepare
            json::JsonObject root{};
            json::JsonArray keysArray{};
            root.SetNamedValue(NonLocalizable::LayoutHotkeysIds::LayoutHotkeysArrayID, keysArray);
            json::to_file(LayoutHotkeys::LayoutHotkeysFileName(), root);

            // test
            LayoutHotkeys::instance().LoadData();
            Assert::AreEqual((size_t)0, LayoutHotkeys::instance().GetHotkeysCount());
        }

        TEST_METHOD (LayoutHotkeysNoFile)
        {
            // test
            LayoutHotkeys::instance().LoadData();
            Assert::AreEqual((size_t)0, LayoutHotkeys::instance().GetHotkeysCount());
        }

        TEST_METHOD (LayoutOptionsSkipInvalidEntries)
        {
            // Editor-shaped options: a favorite without a shortcut and a full layout shortcut.
            // Malformed entries must not discard the valid entries or capture bare keys.
            const auto root = json::JsonObject::Parse(LR"({
                "layout-hotkeys": [{"key": 1, "layout-id": "{33A2B101-06E0-437B-A61E-CDBECF502906}"}],
                "layout-options": [
                    null,
                    42,
                    {"layout-id": "grid", "favorite": true},
                    {"layout-id": "rows", "favorite": true, "shortcut": {"code": 65}},
                    {"layout-id": "focus", "favorite": true, "shortcut": {"ctrl": true, "code": -1}},
                    {"layout-id": "blank", "shortcut": {"ctrl": true, "code": 65.5}},
                    {"layout-id": "columns", "shortcut": {"ctrl": true, "alt": true, "code": 67}}
                ]
            })");
            json::to_file(LayoutHotkeys::LayoutHotkeysFileName(), root);

            auto& hotkeys = LayoutHotkeys::instance();
            hotkeys.LoadData();
            Assert::AreEqual((size_t)1, hotkeys.GetHotkeysCount());
            Assert::IsTrue(hotkeys.IsFavorite(L"GRID"));
            Assert::IsTrue(hotkeys.IsFavorite(L"rows"));
            Assert::IsTrue(hotkeys.IsFavorite(L"focus"));
            const auto& options = hotkeys.GetLayoutOptions();
            Assert::AreEqual((size_t)5, options.size());
            for (size_t i = 0; i < 4; ++i)
            {
                Assert::IsFalse(options[i].shortcut.has_value());
            }

            Assert::IsTrue(options.back().shortcut.has_value());
            Assert::AreEqual((UINT)67, options.back().shortcut->get_code());
            Assert::AreEqual((UINT)(MOD_CONTROL | MOD_ALT | MOD_NOREPEAT), options.back().shortcut->get_modifiers());

            std::filesystem::remove(LayoutHotkeys::LayoutHotkeysFileName());
            hotkeys.LoadData();
            Assert::IsTrue(hotkeys.GetLayoutOptions().empty());
            Assert::IsFalse(hotkeys.IsFavorite(L"grid"));
        }

    };
}
