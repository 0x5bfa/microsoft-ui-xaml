// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.mux.h"
#include "Automation.Peers.ColorPickerSliderAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ColorPickerSliderAutomationPeer : ColorPickerSliderAutomationPeerT<ColorPickerSliderAutomationPeer,
        SliderAutomationPeer, Automation::Provider::IValueProvider>
    {
        using Slider = Controls::Primitives::ColorPickerSlider;
        using Color = winrt::Windows::UI::Color;
        explicit ColorPickerSliderAutomationPeer(Slider const& value) { owner = value; }

        Object GetPatternCore(Pattern const& pattern) override;
        bool IsReadOnly() override { return !IsEnabledCore(); }
        hstring Value();
        using SliderAutomationPeer::SetValue;
        void SetValue(hstring const&);
        void RaiseValueChanged(Color, Color, double, double);

    private:
        hstring describe(Color, double);
    };
}
