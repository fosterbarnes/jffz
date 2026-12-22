using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Markup;

namespace jffz.Settings.Controls;

/// <summary>A key of a shortcut, drawn like a keycap.</summary>
public sealed partial class KeyVisual : UserControl
{
    public static readonly DependencyProperty KeyProperty = DependencyProperty.Register(
        nameof(Key), typeof(string), typeof(KeyVisual), new PropertyMetadata(string.Empty, (d, _) => ((KeyVisual)d).ShowKey()));

    public static readonly DependencyProperty IsErrorProperty = DependencyProperty.Register(
        nameof(IsError), typeof(bool), typeof(KeyVisual), new PropertyMetadata(false, (d, _) => ((KeyVisual)d).ShowState()));

    private const string WindowsLogo =
        "<Viewbox xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'><PathIcon Data='M9 20H0V11H9V20ZM20 20H11V11H20V20ZM9 9H0V0H9V9ZM20 9H11V0H20V9Z' /></Viewbox>";

    public KeyVisual()
    {
        InitializeComponent();
        Loaded += (_, _) =>
        {
            ShowKey();
            ShowState();
        };
        IsEnabledChanged += (_, _) => ShowState();
    }

    public string Key { get => (string)GetValue(KeyProperty); set => SetValue(KeyProperty, value); }

    public bool IsError { get => (bool)GetValue(IsErrorProperty); set => SetValue(IsErrorProperty, value); }

    private void ShowKey() => Face.Content = Key switch
    {
        "Win" => XamlReader.Load(WindowsLogo),
        "Shift" => Glyph("\uE752"),
        "Left" => Glyph("\uE0E2"),
        "Right" => Glyph("\uE0E3"),
        "Up" => Glyph("\uE0E4"),
        "Down" => Glyph("\uE0E5"),
        _ => new TextBlock { Text = Key, FontSize = FontSize, FontWeight = FontWeight, TextLineBounds = TextLineBounds.Tight },
    };

    private Viewbox Glyph(string glyph) => new() { Child = new FontIcon { Glyph = glyph, FontSize = FontSize } };

    private void ShowState() => VisualStateManager.GoToState(this, IsError ? "Error" : IsEnabled ? "Normal" : "Disabled", false);
}
