// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ScrollBarAutomationPeer.mux.g.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollBarAutomationPeer : generated::ScrollBarAutomationPeerT<ScrollBarAutomationPeer>
    {
        explicit ScrollBarAutomationPeer(Controls::Primitives::ScrollBar const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetNameCore() override;
        bool IsContentElementCore() override;
        Point GetClickablePointCore() override;
        AutomationOrientation GetOrientationCore() override;
    };
}
