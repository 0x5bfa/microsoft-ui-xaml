// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RangeBaseAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RangeBaseAutomationPeer : generated::RangeBaseAutomationPeerT<RangeBaseAutomationPeer>
    {
        explicit RangeBaseAutomationPeer(Controls::Primitives::RangeBase const& value) { owner = value; }

        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::RangeValue ? get_strong().as<Object>() :
                FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

        virtual bool IsReadOnly() { return !IsEnabledCore(); }
        virtual double LargeChange() { return Range().LargeChange(); }
        virtual double SmallChange() { return Range().SmallChange(); }
        double Minimum() { return Range().Minimum(); }
        double Maximum() { return Range().Maximum(); }
        double Value() { return Range().Value(); }
        virtual void SetValue(double value)
        {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200)); // UIA_E_ELEMENTNOTENABLED
            auto range = Range();
            if (value < range.Minimum() || value > range.Maximum()) throw hresult_invalid_argument();
            range.Value(value);
        }

    protected:
        RangeBaseAutomationPeer() = default;
        Controls::Primitives::RangeBase Range()
        {
            if (auto control = Owner().try_as<Controls::Primitives::RangeBase>()) return control;
            throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        }
    };
}
