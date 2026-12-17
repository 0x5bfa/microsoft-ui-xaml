// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SliderAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SliderAutomationPeer : generated::SliderAutomationPeerT<SliderAutomationPeer>
    {
        explicit SliderAutomationPeer(Controls::Slider const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        Point GetClickablePointCore() override;
        Peers::AutomationOrientation GetOrientationCore() override;

    protected:
        SliderAutomationPeer() = default;
    };
}
