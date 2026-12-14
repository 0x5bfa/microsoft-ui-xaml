// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/InkToolbarStrokeWidthSlider/InkToolbarStrokeWidthSlider.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/InkToolbarStrokeWidthSliderAutomationPeer/InkToolbarStrokeWidthSliderAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    InkToolbarStrokeWidthSlider::InkToolbarStrokeWidthSlider()
    {
        // Pick up the stock Slider's default style (template, thumb, visuals); this subclass only
        // changes the automation peer, not the presentation.
        initialize(DefaultStyleKeyDescriptor, box_value(L"Microsoft.UI.Xaml.Controls.Slider"));

        ValueChanged({ get_weak(), &InkToolbarStrokeWidthSlider::OnValueChangedEvent });
    }

    Automation::Peers::AutomationPeer InkToolbarStrokeWidthSlider::OnCreateAutomationPeer()
    {
        return Automation::Peers::InkToolbarStrokeWidthSliderAutomationPeer(self().as<Controls::Primitives::InkToolbarStrokeWidthSlider>());
    }

    void InkToolbarStrokeWidthSlider::OnValueChangedEvent(winrt::Windows::Foundation::IInspectable const& /*sender*/, Controls::Primitives::RangeBaseValueChangedEventArgs const& args)
    {
        // Narrator caches the Value pattern string; raise the change so dragging/arrowing re-announces
        // the new absolute size rather than the stale one.
        if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(this->self().as<Controls::Primitives::InkToolbarStrokeWidthSlider>()).try_as<Automation::Peers::InkToolbarStrokeWidthSliderAutomationPeer>())
        {
            winrt::get_self<Automation::Peers::implementation::InkToolbarStrokeWidthSliderAutomationPeer>(peer)->RaiseValueChanged(args.OldValue(), args.NewValue());
        }
    }
}
