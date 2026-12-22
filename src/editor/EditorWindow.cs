using System;
using System.Windows;
using jffz.Editor.Models;
using jffz.Common;

namespace jffz.Editor
{
    public class EditorWindow : Window
    {
        public LayoutModel EditingLayout { get; set; }

        public EditorWindow(LayoutModel editingLayout)
        {
            EditingLayout = editingLayout;
        }

        protected void OnSave(object sender, RoutedEventArgs e)
        {
            Logger.Trace();

            // If new custom Canvas layout is created (i.e. edited Blank layout),
            // its type needs to be updated
            if (EditingLayout.Type == LayoutType.Blank)
            {
                EditingLayout.Type = LayoutType.Custom;
            }

            EditingLayout.Persist();

            App.EditorIO.SerializeLayoutTemplates();
            App.EditorIO.SerializeCustomLayouts();

            Close();
        }

        protected void OnClosed(object sender, EventArgs e)
        {
            App.Overlay.CloseEditor();
        }

        protected void OnCancel(object sender, RoutedEventArgs e)
        {
            // restore backup, clean up
            App.Overlay.EndEditing(EditingLayout);

            // select and draw applied layout
            var settings = ((App)Application.Current).MainWindowSettings;
            settings.SetSelectedModel(settings.AppliedModel);
            App.Overlay.CurrentDataContext = settings.AppliedModel;

            Close();
        }
    }
}
