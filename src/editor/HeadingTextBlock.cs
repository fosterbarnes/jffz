using System.Windows;
using System.Windows.Automation.Peers;
using System.Windows.Controls;

namespace jffz.Editor
{
    public class HeadingTextBlock : TextBlock
    {
        protected override AutomationPeer OnCreateAutomationPeer()
        {
            return new HeadingTextBlockAutomationPeer(this);
        }

        internal sealed class HeadingTextBlockAutomationPeer : TextBlockAutomationPeer
        {
            public HeadingTextBlockAutomationPeer(HeadingTextBlock owner)
                : base(owner)
            {
            }

            protected override AutomationControlType GetAutomationControlTypeCore()
            {
                return AutomationControlType.Header;
            }
        }
    }
}
