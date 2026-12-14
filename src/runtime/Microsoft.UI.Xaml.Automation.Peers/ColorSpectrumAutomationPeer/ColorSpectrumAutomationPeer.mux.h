// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.ColorSpectrumAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ColorSpectrumAutomationPeer : ColorSpectrumAutomationPeerT<ColorSpectrumAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IValueProvider>
    {
        using Spectrum = Controls::Primitives::ColorSpectrum;
        using Color = winrt::Windows::UI::Color;
        using Hsva = winrt::Windows::Foundation::Numerics::float4;
        explicit ColorSpectrumAutomationPeer(Spectrum const& value) { owner = value; }

        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override { return Type::Slider; }
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
        hstring GetClassNameCore() override { return hstring(name_of<Spectrum>()); }
        hstring GetHelpTextCore() override;
        Rect GetBoundingRectangleCore() override;
        Point GetClickablePointCore() override;

        bool IsReadOnly() { return false; }
        hstring Value();
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(hstring const& value);
        void RaiseValueChanged(Color, Color, Hsva, Hsva);
    };
}
