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
    TEST_CLASS (CustomLayoutsUnitTests)
    {

        json::JsonObject CanvasLayoutJson()
        {
            json::JsonObject canvasLayoutJson{};
            canvasLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::UuidID, json::value(L"{ACE817FD-2C51-4E13-903A-84CAB86FD17C}"));
            canvasLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::NameID, json::value(L"Custom canvas layout"));
            canvasLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::TypeID, json::value(NonLocalizable::CustomLayoutsIds::CanvasID));

            json::JsonObject info{};
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::RefWidthID, json::value(1920));
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::RefHeightID, json::value(1080));

            json::JsonArray zonesArray{};
            {
                json::JsonObject zone{};
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::XAxisID, json::value(0));
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::YAxisID, json::value(0));
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::WidthID, json::value(1140));
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::HeightID, json::value(1040));
                zonesArray.Append(zone);
            }
            {
                json::JsonObject zone{};
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::XAxisID, json::value(1140));
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::YAxisID, json::value(649));
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::WidthID, json::value(780));
                zone.SetNamedValue(NonLocalizable::CustomLayoutsIds::HeightID, json::value(391));
                zonesArray.Append(zone);
            }

            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::ZonesID, zonesArray);
            canvasLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::InfoID, info);
            return canvasLayoutJson;
        }

        json::JsonObject GridLayoutJson()
        {
            json::JsonObject gridLayoutJson{};
            gridLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::UuidID, json::value(L"{ACE817FD-2C51-4E13-903A-84CAB86FD17D}"));
            gridLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::NameID, json::value(L"Custom grid layout"));
            gridLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::TypeID, json::value(NonLocalizable::CustomLayoutsIds::GridID));

            json::JsonArray rowsPercentage{};
            rowsPercentage.Append(json::value(5000));
            rowsPercentage.Append(json::value(5000));

            json::JsonArray columnsPercentage{};
            columnsPercentage.Append(json::value(3333));
            columnsPercentage.Append(json::value(5000));
            columnsPercentage.Append(json::value(1667));

            json::JsonArray cells{};
            {
                json::JsonArray cellsRow{};
                cellsRow.Append(json::value(0));
                cellsRow.Append(json::value(1));
                cellsRow.Append(json::value(2));
                cells.Append(cellsRow);
            }
            {
                json::JsonArray cellsRow{};
                cellsRow.Append(json::value(3));
                cellsRow.Append(json::value(1));
                cellsRow.Append(json::value(4));
                cells.Append(cellsRow);
            }

            json::JsonObject info{};
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::RowsID, json::value(2));
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::ColumnsID, json::value(3));
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::RowsPercentageID, rowsPercentage);
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::ColumnsPercentageID, columnsPercentage);
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::CellChildMapID, cells);
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::SensitivityRadiusID, json::value(20));
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::ShowSpacingID, json::value(false));
            info.SetNamedValue(NonLocalizable::CustomLayoutsIds::SpacingID, json::value(16));

            gridLayoutJson.SetNamedValue(NonLocalizable::CustomLayoutsIds::InfoID, info);
            return gridLayoutJson;
        }

        TEST_METHOD_INITIALIZE(Init)
        {
        }

        TEST_METHOD_CLEANUP(CleanUp)
        {
            // Move...FromZonesSettings creates all of these files, clean up
            std::filesystem::remove(AppliedLayouts::AppliedLayoutsFileName());
            std::filesystem::remove(CustomLayouts::CustomLayoutsFileName());
            std::filesystem::remove(LayoutHotkeys::LayoutHotkeysFileName());
            std::filesystem::remove(LayoutTemplates::LayoutTemplatesFileName());
        }

        TEST_METHOD (CustomLayoutsParse)
        {
            // prepare
            json::JsonObject root{};
            json::JsonArray layoutsArray{};

            layoutsArray.Append(CanvasLayoutJson());
            layoutsArray.Append(GridLayoutJson());

            root.SetNamedValue(NonLocalizable::CustomLayoutsIds::CustomLayoutsArrayID, layoutsArray);
            json::to_file(CustomLayouts::CustomLayoutsFileName(), root);

            // test
            CustomLayouts::instance().LoadData();
            Assert::AreEqual((size_t)2, CustomLayouts::instance().GetAllLayouts().size());
            Assert::IsTrue(CustomLayouts::instance().GetLayout(jffzUtils::GuidFromString(L"{ACE817FD-2C51-4E13-903A-84CAB86FD17C}").value()).has_value());
            Assert::IsTrue(CustomLayouts::instance().GetLayout(jffzUtils::GuidFromString(L"{ACE817FD-2C51-4E13-903A-84CAB86FD17D}").value()).has_value());
        }

        TEST_METHOD (CustomLayoutsParseEmpty)
        {
            // prepare
            json::JsonObject root{};
            json::JsonArray layoutsArray{};
            root.SetNamedValue(NonLocalizable::CustomLayoutsIds::CustomLayoutsArrayID, layoutsArray);
            json::to_file(CustomLayouts::CustomLayoutsFileName(), root);

            // test
            CustomLayouts::instance().LoadData();
            Assert::IsTrue(CustomLayouts::instance().GetAllLayouts().empty());
        }

        TEST_METHOD (CustomsLayoutsNoFile)
        {
            // test
            CustomLayouts::instance().LoadData();
            Assert::IsTrue(CustomLayouts::instance().GetAllLayouts().empty());
        }

    };
}
