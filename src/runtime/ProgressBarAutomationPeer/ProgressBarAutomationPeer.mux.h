// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ProgressBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ProgressBarAutomationPeer : generated::ProgressBarAutomationPeerT<ProgressBarAutomationPeer>
    {
        explicit ProgressBarAutomationPeer(Controls::ProgressBar const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::ProgressBar; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::ProgressBar>()); }
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::RangeValue)
                if (auto bar = Owner().try_as<Controls::ProgressBar>(); !bar || bar.IsIndeterminate()) return nullptr;
            return RangeBaseAutomationPeer::GetPatternCore(pattern);
        }
        bool IsReadOnly() override { return true; }
        double SmallChange() override { return std::numeric_limits<double>::quiet_NaN(); }
        double LargeChange() override { return std::numeric_limits<double>::quiet_NaN(); }
        void SetValue(double value) override { Range().Value(value); }
    };
}
