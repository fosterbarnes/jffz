using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Automation;
using Microsoft.UI.Xaml.Controls;

namespace jffz.Settings.Controls;

/// <summary>A heading with settings below it.</summary>
public sealed partial class SettingsGroup : ItemsControl
{
    public static readonly DependencyProperty HeaderProperty = DependencyProperty.Register(
        nameof(Header), typeof(string), typeof(SettingsGroup), new PropertyMetadata(string.Empty, (d, e) => AutomationProperties.SetName(d, (string)e.NewValue)));

    public string Header { get => (string)GetValue(HeaderProperty); set => SetValue(HeaderProperty, value); }
}
