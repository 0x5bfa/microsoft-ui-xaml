// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListPickerFlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListPickerFlyoutPresenterAutomationPeer : generated::ListPickerFlyoutPresenterAutomationPeerT<ListPickerFlyoutPresenterAutomationPeer>
    {
        explicit ListPickerFlyoutPresenterAutomationPeer(Controls::ListPickerFlyoutPresenter const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Pane; }
        hstring GetClassNameCore() override { return L"ListPickerFlyoutPresenter"; }
    };
}
