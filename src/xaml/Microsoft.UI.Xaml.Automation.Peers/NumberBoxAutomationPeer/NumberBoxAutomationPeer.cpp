// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_NUMBERBOX)
    hstring NumberBoxAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto box = Owner().try_as<Controls::NumberBox>(); box && name.empty())
            name = mux::runtime::item_text(box.Header());
        return name;
    }
#else
#include "Automation.Peers.NumberBoxAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    NumberBoxAutomationPeer::NumberBoxAutomationPeer(Controls::NumberBox const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    NumberBoxAutomationPeer::Object NumberBoxAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::RangeValue) return get_strong().as<Automation::Provider::IRangeValueProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }

    hstring NumberBoxAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.NumberBox"; }

    NumberBoxAutomationPeer::Type NumberBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::Spinner; }

    bool NumberBoxAutomationPeer::IsReadOnly() { return false; }

    double NumberBoxAutomationPeer::Minimum() { return Owner().as<Controls::NumberBox>().Minimum(); }

    double NumberBoxAutomationPeer::Maximum() { return Owner().as<Controls::NumberBox>().Maximum(); }

    double NumberBoxAutomationPeer::Value() { return Owner().as<Controls::NumberBox>().Value(); }

    double NumberBoxAutomationPeer::SmallChange() { return Owner().as<Controls::NumberBox>().SmallChange(); }

    double NumberBoxAutomationPeer::LargeChange() { return Owner().as<Controls::NumberBox>().LargeChange(); }

    void NumberBoxAutomationPeer::SetValue(double value) { Owner().as<Controls::NumberBox>().Value(value); }
}
#endif
