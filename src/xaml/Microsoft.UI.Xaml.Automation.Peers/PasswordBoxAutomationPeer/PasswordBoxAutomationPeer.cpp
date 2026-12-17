// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PASSWORDBOX)
    hstring PasswordBoxAutomationPeer::GetAcceleratorKeyCore()
    {
        auto key = FrameworkElementAutomationPeer::GetAcceleratorKeyCore();
        if (auto box = Owner().try_as<Controls::PasswordBox>(); box && key.empty() &&
            box.PasswordRevealMode() == Controls::PasswordRevealMode::Peek)
            key = mux::runtime::localized_string(5334, L"ALT F8 to show password");
        return key;
    }

    hstring PasswordBoxAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto box = Owner().try_as<Controls::PasswordBox>(); box && name.empty())
            name = mux::runtime::item_text(box.Header());
        return name;
    }

    hstring PasswordBoxAutomationPeer::GetHelpTextCore()
    {
        auto help = FrameworkElementAutomationPeer::GetHelpTextCore();
        if (auto box = Owner().try_as<Controls::PasswordBox>(); box && help.empty())
        {
            help = mux::runtime::item_text(box.Description());
            if (help.empty()) help = box.PlaceholderText();
        }
        return help;
    }

    hstring PasswordBoxAutomationPeer::Value()
    {
        throw hresult_error(HRESULT(UIA_E_INVALIDOPERATION));
    }

    void PasswordBoxAutomationPeer::SetValue(hstring const& value)
    {
        auto box = Owner().try_as<Controls::PasswordBox>();
        if (!box) throw hresult_error(UIA_E_ELEMENTNOTAVAILABLE);
        if (!box.IsEnabled()) throw hresult_error(UIA_E_ELEMENTNOTENABLED);
        box.Password(value);
    }
#else
#include "Automation.Peers.PasswordBoxAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PasswordBoxAutomationPeer::PasswordBoxAutomationPeer(Controls::PasswordBox const& value)
    {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }

    PasswordBoxAutomationPeer::Object PasswordBoxAutomationPeer::GetPatternCore(Pattern const& kind)
    {
            if (kind == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(kind);
        }

    hstring PasswordBoxAutomationPeer::GetClassNameCore() { return L"PasswordBox"; }

    PasswordBoxAutomationPeer::Type PasswordBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::Edit; }

    bool PasswordBoxAutomationPeer::IsPasswordCore() { return true; }

    bool PasswordBoxAutomationPeer::IsReadOnly() { return false; }
}
#endif
