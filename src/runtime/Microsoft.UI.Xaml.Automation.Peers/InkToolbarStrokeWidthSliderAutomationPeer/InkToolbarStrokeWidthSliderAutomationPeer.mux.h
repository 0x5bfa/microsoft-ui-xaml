// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SliderAutomationPeer/SliderAutomationPeer.mux.h"
#include "Automation.Peers.InkToolbarStrokeWidthSliderAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarStrokeWidthSliderAutomationPeer : InkToolbarStrokeWidthSliderAutomationPeerT<InkToolbarStrokeWidthSliderAutomationPeer, SliderAutomationPeer>
    {
        using PeerBase = InkToolbarStrokeWidthSliderAutomationPeerT<InkToolbarStrokeWidthSliderAutomationPeer, SliderAutomationPeer>;
        InkToolbarStrokeWidthSliderAutomationPeer(Controls::Primitives::InkToolbarStrokeWidthSlider const& owner);

        // IAutomationPeerOverrides
        winrt::Windows::Foundation::IInspectable GetPatternCore(Automation::Peers::PatternInterface const& patternInterface) override;
        winrt::hstring GetNameCore() override;

        // IValueProvider
        struct WidthValue : winrt::implements<WidthValue, Automation::Provider::IValueProvider>
        {
            explicit WidthValue(Controls::Primitives::RangeBase const& slider) : m_slider(slider) {}
            bool IsReadOnly() { auto slider = m_slider.get(); return !slider || !slider.IsEnabled(); }
            hstring Value();
            void SetValue(hstring const& text);
            weak_ref<Controls::Primitives::RangeBase> m_slider;
        };

        void RaiseValueChanged(double oldValue, double newValue);

    private:
        static winrt::hstring ValueToString(double value);

        // Resolved once at construction (UI thread). Looking a resource up from the GetHelpTextCore UIA
        // callback can escape as a fail-fast, so cache it here like the localized control type.
        winrt::hstring m_rangeFormat;
        winrt::hstring m_nameFormat;
    };
}
