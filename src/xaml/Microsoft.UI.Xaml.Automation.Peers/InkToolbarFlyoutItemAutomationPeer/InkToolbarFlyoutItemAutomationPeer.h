// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InkToolbar/InkToolbarFlyoutItem.h"
#include "Automation.Peers.InkToolbarFlyoutItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarFlyoutItemAutomationPeer : generated::InkToolbarFlyoutItemAutomationPeerT<InkToolbarFlyoutItemAutomationPeer>
    {
        InkToolbarFlyoutItemAutomationPeer(Controls::InkToolbarFlyoutItem const& owner);

        // IAutomationPeerOverrides
        winrt::Windows::Foundation::IInspectable GetPatternCore(Automation::Peers::PatternInterface const& patternInterface) override;

        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override;

        hstring GetClassNameCore() override;

        hstring GetNameCore() override;

        // IInvokeProvider
        void Invoke();

        // ISelectionItemProvider
        bool IsSelected();

        Automation::Provider::IRawElementProviderSimple SelectionContainer();

        void Select();

        void AddToSelection();

        void RemoveFromSelection();

    private:
        static bool IsSelectionItem(com_ptr<Controls::implementation::InkToolbarFlyoutItem> const& owner);

        com_ptr<Controls::implementation::InkToolbarFlyoutItem> GetSelectionItem();

        com_ptr<Controls::implementation::InkToolbarFlyoutItem> GetImpl();
    };
}
