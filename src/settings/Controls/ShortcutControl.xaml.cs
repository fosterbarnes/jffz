using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Automation;
using Microsoft.UI.Xaml.Controls;

namespace jffz.Settings.Controls;

/// <summary>Shows a shortcut and opens the dialog to change it.</summary>
public sealed partial class ShortcutControl : UserControl
{
    public static readonly DependencyProperty ShortcutProperty = DependencyProperty.Register(
        nameof(Shortcut), typeof(Hotkey), typeof(ShortcutControl), new PropertyMetadata(Hotkey.None, (d, _) => ((ShortcutControl)d).ShowKeys()));

    private static bool _isDialogOpen;

    public ShortcutControl()
    {
        InitializeComponent();
        ShowKeys();
    }

    public Hotkey Shortcut { get => (Hotkey)GetValue(ShortcutProperty); set => SetValue(ShortcutProperty, value); }

    public Hotkey DefaultShortcut { get; set; } = Hotkey.None;

    private void ShowKeys()
    {
        var hasKeys = Shortcut != Hotkey.None;
        Keys.ItemsSource = Shortcut.Keys;
        KeysPanel.Visibility = hasKeys ? Visibility.Visible : Visibility.Collapsed;
        AssignPanel.Visibility = hasKeys ? Visibility.Collapsed : Visibility.Visible;
        AutomationProperties.SetHelpText(EditButton, hasKeys ? Shortcut.ToString() : "No shortcut assigned");
    }

    private async void OnClick(object sender, RoutedEventArgs e)
    {
        // A second dialog in the same window would crash.
        if (_isDialogOpen)
        {
            return;
        }

        _isDialogOpen = true;
        try
        {
            var dialog = new ShortcutDialog(Shortcut, DefaultShortcut) { XamlRoot = XamlRoot, RequestedTheme = ActualTheme };
            Shortcut = await dialog.GetShortcutAsync();
        }
        finally
        {
            _isDialogOpen = false;
        }
    }
}
