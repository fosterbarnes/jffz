using System;
using System.Windows;
using System.Windows.Input;
using jffz.Common;
using jffz.Editor.Utils;

namespace jffz.Editor
{
    public partial class App : Application
    {
        public MainWindowSettingsModel MainWindowSettings { get; }

        public static jffzEditorIO EditorIO { get; private set; }

        public static Overlay Overlay { get; private set; }

        // The engine started the editor, and the editor closes with it.
        public static int EngineProcessId { get; set; }

        private ThemeManager _themeManager;

        public App()
        {
            Logger.Init("jffz.Editor");

            EditorIO = new jffzEditorIO();
            Overlay = new Overlay();
            MainWindowSettings = new MainWindowSettingsModel();
        }

        private void OnStartup(object sender, StartupEventArgs e)
        {
            AppDomain.CurrentDomain.UnhandledException += (_, _) =>
                MessageBox.Show(Editor.Properties.Resources.Crash_Report_Message_Box_Text + Constants.IssuesUrl, Editor.Properties.Resources.Editor_App_Title);

            _themeManager = new ThemeManager(this);

            Load(EditorIO.ParseParams);
            ParentProcess.OnExit(EngineProcessId, () => Dispatcher.Invoke(Shutdown));

            Load(EditorIO.ParseLayoutTemplates);
            Load(EditorIO.ParseCustomLayouts);
            Load(EditorIO.ParseDefaultLayouts);
            Load(EditorIO.ParseLayoutHotkeys);
            Load(EditorIO.ParseAppliedLayouts);

            MainWindowSettings.UpdateSelectedLayoutModel();

            Overlay.Show();
        }

        private static void Load(Func<ParsingResult> parse)
        {
            var result = parse();
            if (!result.Result)
            {
                Logger.Error($"{parse.Method.Name} failed: {result.Message}; data: {result.MalformedData}");
                MessageBox.Show(result.Message, Editor.Properties.Resources.Error_Parsing_Data_Title, MessageBoxButton.OK);
            }
        }

        private void OnExit(object sender, ExitEventArgs e)
        {
            _themeManager.Dispose();
            Logger.Info("Exited");
        }

        public void App_KeyUp(object sender, KeyEventArgs e)
        {
            if (e.Key is Key.LeftShift or Key.RightShift)
            {
                MainWindowSettings.IsShiftKeyPressed = false;
            }
        }

        public void App_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key is Key.LeftShift or Key.RightShift)
            {
                MainWindowSettings.IsShiftKeyPressed = true;
            }
            else if (e.Key == Key.Tab && (Keyboard.IsKeyDown(Key.LeftCtrl) || Keyboard.IsKeyDown(Key.RightCtrl)))
            {
                e.Handled = true;
                Overlay.FocusEditor();
            }
        }

        public static void ShowExceptionMessageBox(string message, Exception exception = null)
        {
            string fullMessage = Editor.Properties.Resources.Error_Report + Constants.IssuesUrl + " \n" + message;
            if (exception != null)
            {
                fullMessage += ": " + exception.Message;
            }

            MessageBox.Show(fullMessage, Editor.Properties.Resources.Error_Exception_Message_Box_Title);
        }
    }
}
