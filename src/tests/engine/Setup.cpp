#include "pch.h"

#include <filesystem>

#include <jffzLib/common/SettingsFolder.h>

#include "Util.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

// The tests save settings and layouts, so they get a folder of their own.
namespace
{
    std::filesystem::path TestFolder()
    {
        return std::filesystem::temp_directory_path() / (L"jffz-tests-" + std::to_wstring(GetCurrentProcessId()));
    }
}

TEST_MODULE_INITIALIZE(UseTestFolder)
{
    SettingsFolder::SetRoot(TestFolder());

    // Like the engine, so window sizes are in real pixels.
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

TEST_MODULE_CLEANUP(CloseWindowsAndDeleteTestFolder)
{
    Mocks::CloseWindows();

    std::error_code ignored;
    std::filesystem::remove_all(TestFolder(), ignored);
}
