using System;
using System.Globalization;
using System.Windows;
using System.Windows.Data;

using jffz.Editor.Models;

namespace jffz.Editor.Converters
{
    public class LayoutModelTypeBlankToVisibilityConverter : IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        {
            return (LayoutType)value == LayoutType.Blank ? Visibility.Collapsed : Visibility.Visible;
        }

        public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        {
            return null;
        }
    }
}
