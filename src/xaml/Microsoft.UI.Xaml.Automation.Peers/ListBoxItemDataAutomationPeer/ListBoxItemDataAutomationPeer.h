// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListBoxItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListBoxItemDataAutomationPeer : generated::ListBoxItemDataAutomationPeerT<ListBoxItemDataAutomationPeer>
    {
        ListBoxItemDataAutomationPeer(Object const& item, Peers::ListBoxAutomationPeer const& parent);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        void ScrollIntoView();
        void Realize() override;
    };
}
