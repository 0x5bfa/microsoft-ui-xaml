// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SelectorItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SelectorItemAutomationPeer : generated::SelectorItemAutomationPeerT<SelectorItemAutomationPeer>
    {
        SelectorItemAutomationPeer() = default;
        SelectorItemAutomationPeer(Object const& item, Peers::SelectorAutomationPeer const& parent)
        {
            initialize_item(item, parent);
        }
        Object GetPatternCore(Pattern const&) override;
        bool IsEnabledCore() override;
        int32_t GetPositionInSetCore() override;
        Provider SelectionContainer();
        bool IsSelected();
        virtual void Select();
        virtual void AddToSelection();
        void RemoveFromSelection();
    protected:
        void scroll_into_view();
    private:
        Controls::Primitives::Selector selector();
        int32_t item_index(Controls::Primitives::Selector const&);
    };
}
