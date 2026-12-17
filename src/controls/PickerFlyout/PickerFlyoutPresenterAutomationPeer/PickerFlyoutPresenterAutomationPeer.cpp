// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.PickerFlyoutPresenterAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PickerFlyoutPresenterAutomationPeer::PickerFlyoutPresenterAutomationPeer(Controls::PickerFlyoutPresenter const& value) { owner = value; }

    PickerFlyoutPresenterAutomationPeer::Type PickerFlyoutPresenterAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }

    hstring PickerFlyoutPresenterAutomationPeer::GetNameCore()
    {
            if (auto element = owner.get())
            {
                auto name = Automation::AutomationProperties::GetName(element);
                if (!name.empty()) return name;
            }
            return mux::runtime::localized_string(5239, L"picker", mux::runtime::StringTable::Phone);
        }

    hstring PickerFlyoutPresenterAutomationPeer::GetClassNameCore() { return L"PickerFlyoutPresenter"; }
}
