using System.Windows.Automation.Peers;
using System.Windows.Controls;

namespace jffz.Editor.Controls
{
    /// <summary>
    /// Interaction logic for CustomSlider.xaml
    /// </summary>
    public partial class CustomSlider : Slider
    {
        public CustomSlider()
        {
            InitializeComponent();
        }

        protected override AutomationPeer OnCreateAutomationPeer()
        {
            return new CustomSliderAutomationPeer(this);
        }
    }
}
