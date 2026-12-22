using System;

namespace jffz.Editor.Utils
{
    public class MonitorChangedEventArgs : EventArgs
    {
        public int LastMonitor { get; }

        public MonitorChangedEventArgs(int lastMonitor)
        {
            LastMonitor = lastMonitor;
        }
    }
}
