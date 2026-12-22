namespace jffz.Editor.Models
{
    public static class MonitorConfigurationTypeEnumExtensions
    {
        private const string HorizontalJsonTag = "horizontal";
        private const string VerticalJsonTag = "vertical";

        public static string TypeToString(this MonitorConfigurationType value)
        {
            switch (value)
            {
                case MonitorConfigurationType.Horizontal:
                    return HorizontalJsonTag;
                case MonitorConfigurationType.Vertical:
                    return VerticalJsonTag;
            }

            return HorizontalJsonTag;
        }

        public static MonitorConfigurationType TypeFromString(string value)
        {
            switch (value)
            {
                case HorizontalJsonTag:
                    return MonitorConfigurationType.Horizontal;
                case VerticalJsonTag:
                    return MonitorConfigurationType.Vertical;
            }

            return MonitorConfigurationType.Horizontal;
        }
    }
}
