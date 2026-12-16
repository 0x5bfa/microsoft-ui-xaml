// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ItemsViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ItemsViewAutomationPeer : generated::ItemsViewAutomationPeerT<ItemsViewAutomationPeer>
    {
        explicit ItemsViewAutomationPeer(Controls::ItemsView const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Type GetAutomationControlTypeCore() override { return Type::List; }
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.ItemsView"; }
        Object GetPatternCore(Pattern const&) override;
        bool CanSelectMultiple();
        bool IsSelectionRequired() { return false; }
        com_array<Provider> GetSelection();
    };
}
