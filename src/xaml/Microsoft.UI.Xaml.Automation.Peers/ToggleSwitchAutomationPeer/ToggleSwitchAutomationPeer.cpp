// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TOGGLESWITCH)
    hstring ToggleSwitchAutomationPeer::GetLocalizedControlTypeCore()
    {
        return mux::runtime::localized_string(5240, L"toggle switch");
    }

    hstring ToggleSwitchAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        auto control = Owner().try_as<Controls::ToggleSwitch>();
        if (!name.empty() || !control) return name;
        auto header = mux::runtime::item_text(control.Header());
        auto content = control.IsOn() ? Controls::ToggleSwitch::OnContentProperty() : Controls::ToggleSwitch::OffContentProperty();
        if (control.ReadLocalValue(content) == Xaml::DependencyProperty::UnsetValue()) return header;
        auto text = mux::runtime::item_text(control.GetValue(content));
        return header.empty() ? text : text.empty() ? header : header + L" " + text;
    }

    ToggleSwitchAutomationPeer::Point ToggleSwitchAutomationPeer::GetClickablePointCore()
    {
        if (auto control = Owner().try_as<Controls::ToggleSwitch>())
        {
            auto thumb = get_self<Controls::implementation::ToggleSwitch>(control)->GetTemplateChild(L"SwitchThumb").try_as<Xaml::UIElement>();
            if (thumb)
                if (auto current = Peers::FrameworkElementAutomationPeer::CreatePeerForElement(thumb)) return current.GetClickablePoint();
        }
        return FrameworkElementAutomationPeer::GetClickablePointCore();
    }

    Automation::ToggleState ToggleSwitchAutomationPeer::ToggleState()
    {
        return Owner().as<Controls::ToggleSwitch>().IsOn() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleSwitchAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
#else
#include "Automation.Peers.ToggleSwitchAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ToggleSwitchAutomationPeer::ToggleSwitchAutomationPeer(Controls::ToggleSwitch const& value) { owner = value; }

    ToggleSwitchAutomationPeer::Type ToggleSwitchAutomationPeer::GetAutomationControlTypeCore() { return Type::Button; }

    hstring ToggleSwitchAutomationPeer::GetClassNameCore() { return L"ToggleSwitch"; }

    ToggleSwitchAutomationPeer::Object ToggleSwitchAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::Toggle ? get_strong().as<Object>() : FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
}
#endif
