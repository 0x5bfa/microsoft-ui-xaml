// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PROGRESSRING)
    hstring ProgressRingAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto ring = Owner().try_as<Controls::ProgressRing>(); ring && ring.IsActive() && ring.IsIndeterminate())
            return Controls::implementation::bar_resource(L"ProgressRingIndeterminateStatus", L"Busy") + L" " + name;
        return name;
    }

    hstring ProgressRingAutomationPeer::GetLocalizedControlTypeCore()
    {
        return Controls::implementation::bar_resource(L"ProgressRingName", L"ProgressRing");
    }
#else
#include "Automation.Peers.ProgressRingAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ProgressRingAutomationPeer::ProgressRingAutomationPeer(Controls::ProgressRing const& value) { owner = value; }

    ProgressRingAutomationPeer::Type ProgressRingAutomationPeer::GetAutomationControlTypeCore() { return Type::ProgressBar; }

    hstring ProgressRingAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::ProgressRing>()); }

    ProgressRingAutomationPeer::Object ProgressRingAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern != Pattern::RangeValue) return FrameworkElementAutomationPeer::GetPatternCore(pattern);
            auto ring = Owner().try_as<Controls::ProgressRing>();
            return ring && !ring.IsIndeterminate() ? get_strong().as<Object>() : nullptr;
        }

    bool ProgressRingAutomationPeer::IsReadOnly() { return true; }

    double ProgressRingAutomationPeer::SmallChange() { return std::numeric_limits<double>::quiet_NaN(); }

    double ProgressRingAutomationPeer::LargeChange() { return std::numeric_limits<double>::quiet_NaN(); }

    double ProgressRingAutomationPeer::Minimum() { return Ring().Minimum(); }

    double ProgressRingAutomationPeer::Maximum() { return Ring().Maximum(); }

    double ProgressRingAutomationPeer::Value() { return Ring().Value(); }

    void ProgressRingAutomationPeer::SetValue(double value) { Ring().Value(value); }

    Controls::ProgressRing ProgressRingAutomationPeer::Ring()
    {
            if (auto ring = Owner().try_as<Controls::ProgressRing>()) return ring;
            throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        }
}
#endif
