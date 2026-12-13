// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SliderAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SliderAutomationPeer : generated::SliderAutomationPeerT<SliderAutomationPeer>
    {
        explicit SliderAutomationPeer(Controls::Slider const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"Slider"; }
        Type GetAutomationControlTypeCore() override { return Type::Slider; }
        collections::IVector<Peer> GetChildrenCore() override;
        Point GetClickablePointCore() override { return { NAN, NAN }; }
        Peers::AutomationOrientation GetOrientationCore() override
        {
            return Range().as<Controls::Slider>().Orientation() == Controls::Orientation::Horizontal ?
                Peers::AutomationOrientation::Horizontal : Peers::AutomationOrientation::Vertical;
        }

    protected:
        SliderAutomationPeer() = default;
    };
}
