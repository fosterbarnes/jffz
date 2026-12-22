using System.Windows;

namespace jffz.Editor
{
    /// <summary>
    /// Interaction logic for LayoutOverlayWindow.xaml
    /// </summary>
    public partial class LayoutOverlayWindow : Window
    {
        public LayoutOverlayWindow()
        {
            InitializeComponent();
        }

        private void Window_Loaded(object sender, RoutedEventArgs e)
        {
            Utils.NativeMethods.SetWindowStyleToolWindow(this);
        }
    }
}
