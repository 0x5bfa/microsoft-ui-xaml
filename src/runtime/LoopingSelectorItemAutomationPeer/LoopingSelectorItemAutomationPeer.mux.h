// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.LoopingSelectorItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct LoopingSelectorItemAutomationPeer : generated::LoopingSelectorItemAutomationPeerT<LoopingSelectorItemAutomationPeer>
    {
        explicit LoopingSelectorItemAutomationPeer(Controls::Primitives::LoopingSelectorItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        hstring GetNameCore() override;
        Controls::Primitives::LoopingSelector control();
        int32_t index();
        Object GetPatternCore(Pattern const&) override;
        bool IsSelected();
        Provider SelectionContainer();
        void Select();
        void AddToSelection();
        void RemoveFromSelection();
        void ScrollIntoView() { Select(); }
    };
}
