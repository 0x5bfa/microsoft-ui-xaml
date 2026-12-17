// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ProgressBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ProgressBarAutomationPeer : generated::ProgressBarAutomationPeerT<ProgressBarAutomationPeer>
    {
        explicit ProgressBarAutomationPeer(Controls::ProgressBar const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        bool IsReadOnly() override;
        double SmallChange() override;
        double LargeChange() override;
        void SetValue(double value) override;
    };
}
