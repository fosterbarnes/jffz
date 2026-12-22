using System.Windows;
using System.Windows.Input;

using jffz.Editor.Models;
using jffz.Common;

namespace jffz.Editor
{
    public partial class CanvasEditorWindow : EditorWindow
    {
        public CanvasEditorWindow(CanvasLayoutModel layout)
            : base(layout)
        {
            InitializeComponent();

            KeyUp += CanvasEditorWindow_KeyUp;
            KeyDown += CanvasEditorWindow_KeyDown;
        }

        private void OnAddZone(object sender, RoutedEventArgs e)
        {
            Logger.Info("Add zone");
            if (EditingLayout is CanvasLayoutModel canvas)
            {
                canvas.AddZone();
            }
        }

        protected new void OnCancel(object sender, RoutedEventArgs e)
        {
            Logger.Info("Cancel changes");
            base.OnCancel(sender, e);
        }

        private void CanvasEditorWindow_KeyUp(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Escape)
            {
                OnCancel(sender, null);
            }
        }

        private void CanvasEditorWindow_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.Key == Key.Tab && (Keyboard.IsKeyDown(Key.LeftCtrl) || Keyboard.IsKeyDown(Key.RightCtrl)))
            {
                e.Handled = true;
                App.Overlay.FocusEditor();
            }
        }

        // This is required to fix a WPF rendering bug when using custom chrome
        private void EditorWindow_ContentRendered(object sender, System.EventArgs e)
        {
            InvalidateVisual();
        }
    }
}
