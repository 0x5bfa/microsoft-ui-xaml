// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ItemContainerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ItemContainerAutomationPeer : generated::ItemContainerAutomationPeerT<ItemContainerAutomationPeer>
    {
        ItemContainerAutomationPeer() = default;
        explicit ItemContainerAutomationPeer(Controls::ItemContainer const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.ItemContainer"; }
        hstring GetLocalizedControlTypeCore() override;
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        bool IsSelected();
        Provider SelectionContainer();
        void AddToSelection() { Select(); }
        void RemoveFromSelection();
        void Select();
        void Invoke();
    protected:
        hstring child_name();
    };
}
