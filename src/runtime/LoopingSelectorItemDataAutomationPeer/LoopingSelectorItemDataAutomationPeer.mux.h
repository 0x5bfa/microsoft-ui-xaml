// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.LoopingSelectorItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct LoopingSelectorItemDataAutomationPeer : generated::LoopingSelectorItemDataAutomationPeerT<LoopingSelectorItemDataAutomationPeer>
    {
        LoopingSelectorItemDataAutomationPeer(Peer const& parent, int32_t index, Object const& data);
        void Realize();
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        Object GetPatternCore(Pattern const&) override;
        hstring GetNameCore() override;
        int32_t GetPositionInSetCore() override { return position + 1; }
        int32_t GetSizeOfSetCore() override;
        int32_t position;
        mux::runtime::tracker_ref<Object> item{ tracking };
    };
}
