// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.RatingControlAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RatingControlAutomationPeer : RatingControlAutomationPeerT<RatingControlAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IValueProvider, Automation::Provider::IRangeValueProvider>
    {
        explicit RatingControlAutomationPeer(Controls::RatingControl const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Slider; }
        hstring GetLocalizedControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        bool IsReadOnly() { return rating().IsReadOnly(); }
        double Minimum() { return 0; }
        double Maximum() { return rating().MaxRating(); }
        double SmallChange() { return 1; }
        double LargeChange() { return 1; }

        // The two producers request different ABI types from the same Value getter.
        struct RatingValue
        {
            Controls::RatingControl control;
            operator double() const { return control.Value() == -1 ? 0 : control.Value(); }
            operator hstring() const;
        };
        RatingValue Value() { return { rating() }; }
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(double value) { rating().Value(value); }
        void SetValue(hstring const& value);

    private:
        Controls::RatingControl rating() { return Owner().as<Controls::RatingControl>(); }
    };
}
