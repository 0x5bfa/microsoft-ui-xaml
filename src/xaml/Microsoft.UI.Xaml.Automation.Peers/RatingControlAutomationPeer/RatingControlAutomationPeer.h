// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "Automation.Peers.RatingControlAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RatingControlAutomationPeer : RatingControlAutomationPeerT<RatingControlAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IValueProvider, Automation::Provider::IRangeValueProvider>
    {
        explicit RatingControlAutomationPeer(Controls::RatingControl const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetLocalizedControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        bool IsReadOnly();
        double Minimum();
        double Maximum();
        double SmallChange();
        double LargeChange();

        // The two producers request different ABI types from the same Value getter.
        struct RatingValue
        {
            Controls::RatingControl control;
            operator double() const { return control.Value() == -1 ? 0 : control.Value(); }
            operator hstring() const;
        };
        RatingValue Value();
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(double value);
        void SetValue(hstring const& value);

    private:
        Controls::RatingControl rating();
    };
}
