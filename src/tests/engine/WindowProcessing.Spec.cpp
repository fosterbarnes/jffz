#include "pch.h"

#include <jffzLib/WindowProcessing.h>
#include <jffzLib/Settings.h>
#include <jffzLib/WindowUtils.h>

#include "Util.h"

#include <CppUnitTestLogger.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace Microsoft
{
    namespace VisualStudio
    {
        namespace CppUnitTestFramework
        {
            template<>
            std::wstring ToString<jffzWindowProcessing::ProcessabilityType>(const jffzWindowProcessing::ProcessabilityType& type)
            {
                return std::to_wstring((int)type);
            }

        }
    }
}

namespace jffzUnitTests
{
    TEST_CLASS (WindowProcessingUnitTests)
    {
        HINSTANCE hInst{};

        TEST_METHOD_CLEANUP(CleanUp)
        {
            jffzSettings::instance().SetSettings(Settings{});
        }

        TEST_METHOD (MinimizedWindow)
        {
            HWND window = Mocks::WindowCreate(hInst);
            ShowWindow(window, SW_MINIMIZE);
            std::this_thread::sleep_for(std::chrono::milliseconds(100)); // let ShowWindow finish
            Assert::IsTrue(IsIconic(window));

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Minimized, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ToolWindow)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", WS_EX_TOOLWINDOW);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::ToolWindow, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (InvisibleWindow)
        {
            HWND window = Mocks::WindowCreate(hInst);
            ShowWindow(window, SW_HIDE);
            std::this_thread::sleep_for(std::chrono::milliseconds(100)); // let ShowWindow finish

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::NotVisible, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD(NonRootWindow)
        {
            HWND rootWindow = Mocks::WindowCreate(hInst, L"RootWindow", L"", 0, WS_TILEDWINDOW | WS_CLIPCHILDREN);
            Assert::IsTrue(jffzWindowUtils::IsRoot(rootWindow));

            HWND window = CreateWindow(WC_COMBOBOX, TEXT(""), CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_OVERLAPPED | WS_VISIBLE, 0, 0, 10, 10, rootWindow, NULL, hInst, NULL);
            Assert::IsFalse(jffzWindowUtils::IsRoot(window));

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::NonRootWindow, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (Popup_App)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_TILEDWINDOW | WS_POPUP);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (Popup_Menu)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_POPUP | WS_TILED | WS_CLIPCHILDREN | WS_CLIPSIBLINGS);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::NonProcessablePopupWindow, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (Popup_MenuEdge)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_POPUP | WS_TILED | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_THICKFRAME | WS_SIZEBOX);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::NonProcessablePopupWindow, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (Popup_Calculator)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_BORDER | WS_CLIPSIBLINGS | WS_DLGFRAME | WS_GROUP | WS_POPUP | WS_POPUPWINDOW | WS_SIZEBOX | WS_TABSTOP | WS_TILEDWINDOW);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (Popup_CalculatorTopmost)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_BORDER | WS_CAPTION | WS_CLIPSIBLINGS | WS_DLGFRAME | WS_OVERLAPPED | WS_POPUP | WS_POPUPWINDOW | WS_SIZEBOX | WS_SYSMENU | WS_THICKFRAME);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD(Popup_FacebookMessenger)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_GROUP | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_POPUP | WS_TABSTOP | WS_THICKFRAME);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ChildWindow_OptionDisabled)
        {
            jffzSettings::instance().SetSettings(Settings{ .allowSnapChildWindows = false });
            HWND parentWindow = Mocks::WindowCreate(hInst, L"", L"", 0, WS_TILEDWINDOW);
            if (!IsWindowVisible(parentWindow))
            {
                // skip the test if the parent window isn't visible.
                // test can run locally, but will fail in CI because of the configuration
                return;
            }

            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, 0, parentWindow);
            Assert::IsTrue(IsWindowVisible(window), L"Child window not visible");
            Assert::IsTrue(jffzWindowUtils::HasVisibleOwner(window), L"Child window doesn't have visible owner");

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::ChildWindow, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ChildWindow_OptionEnabled)
        {
            jffzSettings::instance().SetSettings(Settings{ .allowSnapChildWindows = true });
            HWND parentWindow = Mocks::WindowCreate(hInst, L"", L"", 0, WS_TILEDWINDOW);
            if (!IsWindowVisible(parentWindow))
            {
                // skip the test if the parent window isn't visible.
                // test can run locally, but will fail in CI because of the configuration
                return;
            }

            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, 0, parentWindow);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ExcludedApp_ByDefault)
        {
            // set class from the excluded list
            HWND window = Mocks::WindowCreate(hInst, L"", L"SysListView32");

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Excluded, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ExcludedApp_ByDefault_SplashScreen)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"MsoSplash");

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Excluded, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ExcludedApp_ByUser)
        {
            // case-sensitive, should be uppercase
            jffzSettings::instance().SetSettings(Settings{ .excludedAppsArray = { L"TEST_EXCLUDED" } });

            // exclude by window title
            HWND window = Mocks::WindowCreate(hInst, L"Test_Excluded");

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Excluded, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (LaunchedByWorkspaces)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_TILEDWINDOW);
            SetPropW(window, L"PowerToys_LaunchedByWorkspaces", reinterpret_cast<HANDLE>(1));

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsFalse(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }

        TEST_METHOD (ProcessableWindow)
        {
            HWND window = Mocks::WindowCreate(hInst, L"", L"", 0, WS_TILEDWINDOW);

            Assert::AreEqual(jffzWindowProcessing::ProcessabilityType::Processable, jffzWindowProcessing::DefineWindowType(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableAutomatically(window));
            Assert::IsTrue(jffzWindowProcessing::IsProcessableManually(window));
        }
    };
}
