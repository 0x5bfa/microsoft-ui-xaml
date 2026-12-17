// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.MenuFlyoutPresenterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct MenuFlyoutPresenterAutomationPeer : generated::MenuFlyoutPresenterAutomationPeerT<MenuFlyoutPresenterAutomationPeer>
    {
        explicit MenuFlyoutPresenterAutomationPeer(Controls::MenuFlyoutPresenter const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override;
    };
}
