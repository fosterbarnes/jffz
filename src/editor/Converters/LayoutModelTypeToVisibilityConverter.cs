using System;
using System.Windows;
using System.Windows.Data;

using jffz.Editor.Models;

namespace jffz.Editor.Converters
{
    public class LayoutModelTypeToVisibilityConverter : IValueConverter
    {
        public object Convert(object value, Type targetType, object parameter, System.Globalization.CultureInfo culture)
        {
            return value is CanvasLayoutModel ? Visibility.Collapsed : Visibility.Visible;
        }

        public object ConvertBack(object value, Type targetType, object parameter, System.Globalization.CultureInfo culture)
        {
            return null;
        }
    }
}
