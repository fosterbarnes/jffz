using System;
using System.Windows.Controls;

namespace jffz.Editor
{
    public class SplitEventArgs : EventArgs
    {
        public SplitEventArgs()
        {
        }

        public SplitEventArgs(Orientation orientation, int offset)
        {
            Orientation = orientation;
            Offset = offset;
        }

        public Orientation Orientation { get; }

        public int Offset { get; }
    }

    public delegate void SplitEventHandler(object sender, SplitEventArgs args);
}
