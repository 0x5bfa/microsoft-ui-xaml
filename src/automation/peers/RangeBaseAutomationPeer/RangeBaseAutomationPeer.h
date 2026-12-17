// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RangeBaseAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RangeBaseAutomationPeer : generated::RangeBaseAutomationPeerT<RangeBaseAutomationPeer>
    {
        explicit RangeBaseAutomationPeer(Controls::Primitives::RangeBase const& value);

        Object GetPatternCore(Pattern const& pattern) override;

        virtual bool IsReadOnly();
        virtual double LargeChange();
        virtual double SmallChange();
        double Minimum();
        double Maximum();
        double Value();
        virtual void SetValue(double value);

    protected:
        RangeBaseAutomationPeer() = default;
        Controls::Primitives::RangeBase Range();
    };
}
