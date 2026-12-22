using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace jffz.Settings;

public sealed partial class SettingsPage : UserControl
{
    public SettingsPage()
    {
        InitializeComponent();
    }

    public SettingsViewModel Settings { get; set; } = null!;

    private void OnOpenEditor(object sender, RoutedEventArgs e) => Settings.OpenEditor();
}
