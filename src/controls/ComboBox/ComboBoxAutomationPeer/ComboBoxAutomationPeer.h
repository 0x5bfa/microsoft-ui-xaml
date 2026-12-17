// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ComboBoxAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ComboBoxAutomationPeer : generated::ComboBoxAutomationPeerT<ComboBoxAutomationPeer>
    {
        explicit ComboBoxAutomationPeer(Controls::ComboBox const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const&) override;
        Object GetPatternCore(Pattern const&) override;
        collections::IVector<Peer> GetChildrenCore() override;
        hstring GetNameCore() override;
        hstring GetHelpTextCore() override;
        bool IsSelectionRequired() override;
        bool IsReadOnly();
        hstring Value();
        void SetValue(hstring const&);
        Automation::ExpandCollapseState ExpandCollapseState();
        void Collapse();
        void Expand();
        bool IsModal();
        bool IsTopmost();
        bool Maximizable();
        bool Minimizable();
        Automation::WindowInteractionState InteractionState();
        Automation::WindowVisualState VisualState();
        void Close();
        void SetVisualState(Automation::WindowVisualState const&);
        bool WaitForInputIdle(int32_t);
    };
}
