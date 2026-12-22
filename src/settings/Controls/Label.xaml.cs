using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;

namespace jffz.Settings.Controls;

/// <summary>Text that turns gray when it is disabled, which a TextBlock can't do.</summary>
public sealed partial class Label : UserControl
{
    public static readonly DependencyProperty TextProperty = DependencyProperty.Register(
        nameof(Text), typeof(string), typeof(Label), new PropertyMetadata(string.Empty));

    public Label()
    {
        InitializeComponent();
        Loaded += (_, _) => ShowState();
        IsEnabledChanged += (_, _) => ShowState();
    }

    public string Text { get => (string)GetValue(TextProperty); set => SetValue(TextProperty, value); }

    private void ShowState() => VisualStateManager.GoToState(this, IsEnabled ? "Normal" : "Disabled", false);
}
