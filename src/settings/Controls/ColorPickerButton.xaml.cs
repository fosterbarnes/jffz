using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Windows.UI;

namespace jffz.Settings.Controls;

public sealed partial class ColorPickerButton : UserControl
{
    public static readonly DependencyProperty SelectedColorProperty = DependencyProperty.Register(
        nameof(SelectedColor), typeof(Color), typeof(ColorPickerButton), new PropertyMetadata(default(Color)));

    public ColorPickerButton()
    {
        InitializeComponent();
        IsEnabledChanged += (_, _) => ShowState();
        Loaded += (_, _) => ShowState();
    }

    public Color SelectedColor { get => (Color)GetValue(SelectedColorProperty); set => SetValue(SelectedColorProperty, value); }

    private void ShowState() => Preview.Opacity = IsEnabled ? 1 : 0.2;
}
