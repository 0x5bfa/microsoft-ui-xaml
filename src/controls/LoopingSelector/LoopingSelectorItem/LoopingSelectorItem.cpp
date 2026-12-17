// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LOOPINGSELECTORPEERS)
    LoopingSelectorItem::Peer LoopingSelectorItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::LoopingSelectorItemAutomationPeer>(
            self().as<Primitives::LoopingSelectorItem>()).as<Peer>();
    }
#else
#include "Controls.Primitives.LoopingSelectorItem.factory.g.inl"
#endif
