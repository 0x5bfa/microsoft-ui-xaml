// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.DatePickerFlyoutPresenterAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    DatePickerFlyoutPresenterAutomationPeer::DatePickerFlyoutPresenterAutomationPeer(Controls::DatePickerFlyoutPresenter const& value) { owner = value; }

    DatePickerFlyoutPresenterAutomationPeer::Type DatePickerFlyoutPresenterAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }

    hstring DatePickerFlyoutPresenterAutomationPeer::GetNameCore()
    {
            if (auto element = owner.get())
            {
                auto name = Automation::AutomationProperties::GetName(element);
                if (!name.empty()) return name;
            }
            return mux::runtime::localized_string(5230, L"datepicker", mux::runtime::StringTable::Phone);
        }

    hstring DatePickerFlyoutPresenterAutomationPeer::GetClassNameCore() { return L"DatePickerFlyoutPresenter"; }
}
