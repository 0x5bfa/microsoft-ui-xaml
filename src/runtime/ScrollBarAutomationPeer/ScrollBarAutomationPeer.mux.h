// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ScrollBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollBarAutomationPeer : generated::ScrollBarAutomationPeerT<ScrollBarAutomationPeer>
    {
        explicit ScrollBarAutomationPeer(Controls::Primitives::ScrollBar const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::ScrollBar; }
        hstring GetClassNameCore() override { return L"ScrollBar"; }
        bool IsContentElementCore() override { return false; }
        Point GetClickablePointCore() override { return { NAN, NAN }; }
        AutomationOrientation GetOrientationCore() override
        {
            return Range().as<Controls::Primitives::ScrollBar>().Orientation() == Controls::Orientation::Horizontal ?
                AutomationOrientation::Horizontal : AutomationOrientation::Vertical;
        }
    };
}
