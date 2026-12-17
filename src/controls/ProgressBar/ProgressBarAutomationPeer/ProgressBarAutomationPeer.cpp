// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PROGRESSBAR)
    hstring ProgressBarAutomationPeer::GetNameCore()
    {
        auto name = RangeBaseAutomationPeer::GetNameCore();
        if (auto bar = Owner().try_as<Controls::ProgressBar>())
        {
            using Controls::implementation::bar_resource;
            if (bar.ShowError()) return bar_resource(L"ProgressBarErrorStatus", L"Error") + name;
            if (bar.ShowPaused()) return bar_resource(L"ProgressBarPausedStatus", L"Paused") + name;
            if (bar.IsIndeterminate()) return bar_resource(L"ProgressBarIndeterminateStatus", L"Busy") + name;
        }
        return name;
    }
#else
#include "Automation.Peers.ProgressBarAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ProgressBarAutomationPeer::ProgressBarAutomationPeer(Controls::ProgressBar const& value) { owner = value; }

    ProgressBarAutomationPeer::Type ProgressBarAutomationPeer::GetAutomationControlTypeCore() { return Type::ProgressBar; }

    hstring ProgressBarAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::ProgressBar>()); }

    ProgressBarAutomationPeer::Object ProgressBarAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern == Pattern::RangeValue)
                if (auto bar = Owner().try_as<Controls::ProgressBar>(); !bar || bar.IsIndeterminate()) return nullptr;
            return RangeBaseAutomationPeer::GetPatternCore(pattern);
        }

    bool ProgressBarAutomationPeer::IsReadOnly() { return true; }

    double ProgressBarAutomationPeer::SmallChange() { return std::numeric_limits<double>::quiet_NaN(); }

    double ProgressBarAutomationPeer::LargeChange() { return std::numeric_limits<double>::quiet_NaN(); }

    void ProgressBarAutomationPeer::SetValue(double value) { Range().Value(value); }
}
#endif
