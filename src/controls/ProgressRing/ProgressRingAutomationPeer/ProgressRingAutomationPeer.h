// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ProgressRingAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ProgressRingAutomationPeer : generated::ProgressRingAutomationPeerT<ProgressRingAutomationPeer>
    {
        explicit ProgressRingAutomationPeer(Controls::ProgressRing const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        bool IsReadOnly();
        double SmallChange();
        double LargeChange();
        double Minimum();
        double Maximum();
        double Value();
        void SetValue(double value);

    private:
        Controls::ProgressRing Ring();
    };
}
