// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ProgressRingAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ProgressRingAutomationPeer : generated::ProgressRingAutomationPeerT<ProgressRingAutomationPeer>
    {
        explicit ProgressRingAutomationPeer(Controls::ProgressRing const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::ProgressBar; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::ProgressRing>()); }
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern != Pattern::RangeValue) return FrameworkElementAutomationPeer::GetPatternCore(pattern);
            auto ring = Owner().try_as<Controls::ProgressRing>();
            return ring && !ring.IsIndeterminate() ? get_strong().as<Object>() : nullptr;
        }
        bool IsReadOnly() { return true; }
        double SmallChange() { return std::numeric_limits<double>::quiet_NaN(); }
        double LargeChange() { return std::numeric_limits<double>::quiet_NaN(); }
        double Minimum() { return Ring().Minimum(); }
        double Maximum() { return Ring().Maximum(); }
        double Value() { return Ring().Value(); }
        void SetValue(double value) { Ring().Value(value); }

    private:
        Controls::ProgressRing Ring()
        {
            if (auto ring = Owner().try_as<Controls::ProgressRing>()) return ring;
            throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        }
    };
}
