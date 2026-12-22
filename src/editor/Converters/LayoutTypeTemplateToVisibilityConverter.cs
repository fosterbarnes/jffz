using System;
using System.Globalization;
using System.Windows;
using System.Windows.Data;

using jffz.Editor.Models;

namespace jffz.Editor.Converters
{
    public class LayoutTypeTemplateToVisibilityConverter : IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        {
            return (LayoutType)value != LayoutType.Custom ? Visibility.Visible : Visibility.Collapsed;
        }

        public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        {
            return null;
        }
    }
}
