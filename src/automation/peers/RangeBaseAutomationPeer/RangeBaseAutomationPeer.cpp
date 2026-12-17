// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.RangeBaseAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RangeBaseAutomationPeer::RangeBaseAutomationPeer(Controls::Primitives::RangeBase const& value) { owner = value; }

    RangeBaseAutomationPeer::Object RangeBaseAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::RangeValue ? get_strong().as<Object>() :
                FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    bool RangeBaseAutomationPeer::IsReadOnly() { return !IsEnabledCore(); }

    double RangeBaseAutomationPeer::LargeChange() { return Range().LargeChange(); }

    double RangeBaseAutomationPeer::SmallChange() { return Range().SmallChange(); }

    double RangeBaseAutomationPeer::Minimum() { return Range().Minimum(); }

    double RangeBaseAutomationPeer::Maximum() { return Range().Maximum(); }

    double RangeBaseAutomationPeer::Value() { return Range().Value(); }

    void RangeBaseAutomationPeer::SetValue(double value)
    {
            if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200)); // UIA_E_ELEMENTNOTENABLED
            auto range = Range();
            if (value < range.Minimum() || value > range.Maximum()) throw hresult_invalid_argument();
            range.Value(value);
        }

    Controls::Primitives::RangeBase RangeBaseAutomationPeer::Range()
    {
            if (auto control = Owner().try_as<Controls::Primitives::RangeBase>()) return control;
            throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        }
}
