using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace jffz.Settings.Controls;

/// <summary>One line with a warning or an error.</summary>
public sealed partial class Notice : UserControl
{
    public Notice()
    {
        InitializeComponent();
    }

    /// <summary>Without a message, there is nothing to see.</summary>
    public void Show(string? message, bool isError)
    {
        Message.Text = message ?? string.Empty;
        Visibility = message == null ? Visibility.Collapsed : Visibility.Visible;
        VisualStateManager.GoToState(this, isError ? "Error" : "Warning", false);
    }
}
