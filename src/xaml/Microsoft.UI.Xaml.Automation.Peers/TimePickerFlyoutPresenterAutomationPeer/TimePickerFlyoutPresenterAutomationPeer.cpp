// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.TimePickerFlyoutPresenterAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TimePickerFlyoutPresenterAutomationPeer::TimePickerFlyoutPresenterAutomationPeer(Controls::TimePickerFlyoutPresenter const& value) { owner = value; }

    TimePickerFlyoutPresenterAutomationPeer::Type TimePickerFlyoutPresenterAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }

    hstring TimePickerFlyoutPresenterAutomationPeer::GetNameCore()
    {
            if (auto element = owner.get())
            {
                auto name = Automation::AutomationProperties::GetName(element);
                if (!name.empty()) return name;
            }
            return mux::runtime::localized_string(5234, L"timepicker", mux::runtime::StringTable::Phone);
        }

    hstring TimePickerFlyoutPresenterAutomationPeer::GetClassNameCore() { return L"TimePickerFlyoutPresenter"; }
}
