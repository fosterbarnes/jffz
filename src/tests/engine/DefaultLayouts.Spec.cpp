#include "pch.h"
#include <filesystem>

#include <jffzLib/data/DefaultLayouts.h>
#include <jffzLib/data/LayoutDefaults.h>
#include <jffzLib/util.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace jffzUnitTests
{
    TEST_CLASS (DefaultLayoutsUnitTests)
    {
        TEST_METHOD_CLEANUP(CleanUp)
        {
            std::filesystem::remove(DefaultLayouts::DefaultLayoutsFileName());
        }

        TEST_METHOD (DefaultLayoutsParse)
        {
            // prepare
            json::JsonObject root{};
            json::JsonArray layoutsArray{};

            // custom, horizontal
            {
                json::JsonObject layout{};
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::UuidID, json::value(L"{ACE817FD-2C51-4E13-903A-84CAB86FD17C}"));
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::TypeID, json::value(L"custom"));

                json::JsonObject obj{};
                obj.SetNamedValue(NonLocalizable::DefaultLayoutsIds::MonitorConfigurationTypeID, json::value(L"horizontal"));
                obj.SetNamedValue(NonLocalizable::DefaultLayoutsIds::LayoutID, layout);
                layoutsArray.Append(obj);
            }

            // template, vertical
            {
                json::JsonObject layout{};
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::TypeID, json::value(L"grid"));
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::ShowSpacingID, json::value(true));
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::SpacingID, json::value(1));
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::ZoneCountID, json::value(4));
                layout.SetNamedValue(NonLocalizable::DefaultLayoutsIds::SensitivityRadiusID, json::value(30));

                json::JsonObject obj{};
                obj.SetNamedValue(NonLocalizable::DefaultLayoutsIds::MonitorConfigurationTypeID, json::value(L"vertical"));
                obj.SetNamedValue(NonLocalizable::DefaultLayoutsIds::LayoutID, layout);
                layoutsArray.Append(obj);
            }

            root.SetNamedValue(NonLocalizable::DefaultLayoutsIds::DefaultLayoutsArrayID, layoutsArray);
            json::to_file(DefaultLayouts::DefaultLayoutsFileName(), root);

            // test
            DefaultLayouts::instance().LoadData();

            LayoutData horizontal{
                .uuid = jffzUtils::GuidFromString(L"{ACE817FD-2C51-4E13-903A-84CAB86FD17C}").value(),
                .type = jffzDataTypes::ZoneSetLayoutType::Custom
            };
            Assert::IsTrue(horizontal == DefaultLayouts::instance().GetDefaultLayout(MonitorConfigurationType::Horizontal));

            LayoutData vertical{
                .uuid = GUID_NULL,
                .type = jffzDataTypes::ZoneSetLayoutType::Grid,
                .showSpacing = true,
                .spacing = 1,
                .zoneCount = 4,
                .sensitivityRadius = 30
            };
            Assert::IsTrue(vertical == DefaultLayouts::instance().GetDefaultLayout(MonitorConfigurationType::Vertical));
        }

            TEST_METHOD (DefaultLayoutsParseEmpty)
            {
                // prepare
                json::JsonObject root{};
                json::JsonArray layoutsArray{};
                root.SetNamedValue(NonLocalizable::DefaultLayoutsIds::DefaultLayoutsArrayID, layoutsArray);
                json::to_file(DefaultLayouts::DefaultLayoutsFileName(), root);

                // test
                DefaultLayouts::instance().LoadData();

                LayoutData priorityGrid{
                    .uuid = GUID_NULL,
                    .type = jffzDataTypes::ZoneSetLayoutType::PriorityGrid,
                    .showSpacing = DefaultValues::ShowSpacing,
                    .spacing = DefaultValues::Spacing,
                    .zoneCount = DefaultValues::ZoneCount,
                    .sensitivityRadius = DefaultValues::SensitivityRadius
                };

                LayoutData rows{
                    .uuid = GUID_NULL,
                    .type = jffzDataTypes::ZoneSetLayoutType::Rows,
                    .showSpacing = DefaultValues::ShowSpacing,
                    .spacing = DefaultValues::Spacing,
                    .zoneCount = DefaultValues::ZoneCount,
                    .sensitivityRadius = DefaultValues::SensitivityRadius
                };

                Assert::IsTrue(priorityGrid == DefaultLayouts::instance().GetDefaultLayout(MonitorConfigurationType::Horizontal));
                Assert::IsTrue(rows == DefaultLayouts::instance().GetDefaultLayout(MonitorConfigurationType::Vertical));
            }

            TEST_METHOD (DefaultLayoutsNoFile)
            {
                LayoutData priorityGrid{
                    .uuid = GUID_NULL,
                    .type = jffzDataTypes::ZoneSetLayoutType::PriorityGrid,
                    .showSpacing = DefaultValues::ShowSpacing,
                    .spacing = DefaultValues::Spacing,
                    .zoneCount = DefaultValues::ZoneCount,
                    .sensitivityRadius = DefaultValues::SensitivityRadius
                };

                LayoutData rows{
                    .uuid = GUID_NULL,
                    .type = jffzDataTypes::ZoneSetLayoutType::Rows,
                    .showSpacing = DefaultValues::ShowSpacing,
                    .spacing = DefaultValues::Spacing,
                    .zoneCount = DefaultValues::ZoneCount,
                    .sensitivityRadius = DefaultValues::SensitivityRadius
                };

                // test
                DefaultLayouts::instance().LoadData();

                Assert::IsTrue(priorityGrid == DefaultLayouts::instance().GetDefaultLayout(MonitorConfigurationType::Horizontal));
                Assert::IsTrue(rows == DefaultLayouts::instance().GetDefaultLayout(MonitorConfigurationType::Vertical));
            }
    };
}
