// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ComboBoxAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ComboBoxAutomationPeer : generated::ComboBoxAutomationPeerT<ComboBoxAutomationPeer>
    {
        explicit ComboBoxAutomationPeer(Controls::ComboBox const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"ComboBox"; }
        Type GetAutomationControlTypeCore() override { return Type::ComboBox; }
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const&) override;
        Object GetPatternCore(Pattern const&) override;
        collections::IVector<Peer> GetChildrenCore() override;
        hstring GetNameCore() override;
        hstring GetHelpTextCore() override;
        bool IsSelectionRequired() override { return true; }
        bool IsReadOnly();
        hstring Value();
        void SetValue(hstring const&);
        Automation::ExpandCollapseState ExpandCollapseState();
        void Collapse();
        void Expand();
        bool IsModal() { return true; }
        bool IsTopmost() { return true; }
        bool Maximizable() { return false; }
        bool Minimizable() { return false; }
        Automation::WindowInteractionState InteractionState() { return Automation::WindowInteractionState::Running; }
        Automation::WindowVisualState VisualState() { return Automation::WindowVisualState::Normal; }
        void Close();
        void SetVisualState(Automation::WindowVisualState const&);
        bool WaitForInputIdle(int32_t);
    };
}
