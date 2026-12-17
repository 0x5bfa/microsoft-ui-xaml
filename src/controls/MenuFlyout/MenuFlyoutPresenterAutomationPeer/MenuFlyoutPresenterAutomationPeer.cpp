// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.MenuFlyoutPresenterAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    MenuFlyoutPresenterAutomationPeer::MenuFlyoutPresenterAutomationPeer(Controls::MenuFlyoutPresenter const& value) { owner = value; }

    MenuFlyoutPresenterAutomationPeer::Type MenuFlyoutPresenterAutomationPeer::GetAutomationControlTypeCore() { return Type::Menu; }

    hstring MenuFlyoutPresenterAutomationPeer::GetClassNameCore() { return L"MenuFlyout"; }

    Peers::ItemAutomationPeer MenuFlyoutPresenterAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
            if (item.try_as<Controls::MenuFlyoutSeparator>()) return nullptr;
            return ItemsControlAutomationPeer::OnCreateItemAutomationPeer(item);
        }
}
