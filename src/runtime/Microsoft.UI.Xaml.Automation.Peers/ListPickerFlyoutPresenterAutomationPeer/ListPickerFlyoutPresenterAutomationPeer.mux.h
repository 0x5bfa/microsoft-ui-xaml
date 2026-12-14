// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"

#include "Automation.Peers.ListPickerFlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListPickerFlyoutPresenterAutomationPeer : generated::ListPickerFlyoutPresenterAutomationPeerT<ListPickerFlyoutPresenterAutomationPeer>
    {
        explicit ListPickerFlyoutPresenterAutomationPeer(Controls::ListPickerFlyoutPresenter const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Pane; }
        hstring GetNameCore() override
        {
            if (auto element = owner.get())
            {
                auto name = Automation::AutomationProperties::GetName(element);
                if (!name.empty()) return name;
            }
            return mux::runtime::localized_string(5238, L"listpicker", mux::runtime::StringTable::Phone);
        }
        hstring GetClassNameCore() override { return L"ListPickerFlyoutPresenter"; }
    };
}
