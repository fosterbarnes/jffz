namespace jffz.Editor.Data
{
    public enum CustomLayout
    {
        Canvas,
        Grid,
    }

    public static class CustomLayoutEnumExtension
    {
        private const string CanvasJsonTag = "canvas";
        private const string GridJsonTag = "grid";

        public static string TypeToString(this CustomLayout value)
        {
            switch (value)
            {
                case CustomLayout.Canvas:
                    return CanvasJsonTag;
                case CustomLayout.Grid:
                    return GridJsonTag;
            }

            return CanvasJsonTag;
        }

        public static CustomLayout TypeFromString(string value)
        {
            switch (value)
            {
                case CanvasJsonTag:
                    return CustomLayout.Canvas;
                case GridJsonTag:
                    return CustomLayout.Grid;
            }

            return CustomLayout.Canvas;
        }
    }
}
