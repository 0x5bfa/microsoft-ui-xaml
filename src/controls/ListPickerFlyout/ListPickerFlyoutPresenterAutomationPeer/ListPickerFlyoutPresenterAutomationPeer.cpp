// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ListPickerFlyoutPresenterAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListPickerFlyoutPresenterAutomationPeer::ListPickerFlyoutPresenterAutomationPeer(Controls::ListPickerFlyoutPresenter const& value) { owner = value; }

    ListPickerFlyoutPresenterAutomationPeer::Type ListPickerFlyoutPresenterAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }

    hstring ListPickerFlyoutPresenterAutomationPeer::GetNameCore()
    {
            if (auto element = owner.get())
            {
                auto name = Automation::AutomationProperties::GetName(element);
                if (!name.empty()) return name;
            }
            return mux::runtime::localized_string(5238, L"listpicker", mux::runtime::StringTable::Phone);
        }

    hstring ListPickerFlyoutPresenterAutomationPeer::GetClassNameCore() { return L"ListPickerFlyoutPresenter"; }
}
