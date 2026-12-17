// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "Automation.Peers.NumberBoxAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct NumberBoxAutomationPeer : NumberBoxAutomationPeerT<NumberBoxAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::IRangeValueProvider>
    {
        explicit NumberBoxAutomationPeer(Controls::NumberBox const& value);
        Object GetPatternCore(Pattern const& kind) override;
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        hstring GetNameCore() override;
        bool IsReadOnly();
        double Minimum();
        double Maximum();
        double Value();
        double SmallChange();
        double LargeChange();
        using FrameworkElementAutomationPeer::SetValue;
        void SetValue(double value);
    };
}
