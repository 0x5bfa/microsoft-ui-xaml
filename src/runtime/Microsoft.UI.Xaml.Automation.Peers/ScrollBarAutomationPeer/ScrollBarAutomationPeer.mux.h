// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ScrollBarAutomationPeer.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollBarAutomationPeer : generated::ScrollBarAutomationPeerT<ScrollBarAutomationPeer>
    {
        explicit ScrollBarAutomationPeer(Controls::Primitives::ScrollBar const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::ScrollBar; }
        hstring GetClassNameCore() override { return L"ScrollBar"; }
        hstring GetNameCore() override
        {
            auto name = RangeBaseAutomationPeer::GetNameCore();
            if (!name.empty()) return name;
            return GetOrientationCore() == AutomationOrientation::Horizontal ?
                mux::runtime::localized_string(5282, L"Horizontal") : mux::runtime::localized_string(5281, L"Vertical");
        }
        bool IsContentElementCore() override { return false; }
        Point GetClickablePointCore() override { return { NAN, NAN }; }
        AutomationOrientation GetOrientationCore() override
        {
            return Range().as<Controls::Primitives::ScrollBar>().Orientation() == Controls::Orientation::Horizontal ?
                AutomationOrientation::Horizontal : AutomationOrientation::Vertical;
        }
    };
}
