// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ComboBoxItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ComboBoxItemAutomationPeer : generated::ComboBoxItemAutomationPeerT<ComboBoxItemAutomationPeer>
    {
        explicit ComboBoxItemAutomationPeer(Controls::ComboBoxItem const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        bool IsOffscreenCore() override;
        Rect GetBoundingRectangleCore() override;
    private:
        Controls::ComboBox closed_parent();
    };
}
