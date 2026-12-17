// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ScrollBarAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ScrollBarAutomationPeer::ScrollBarAutomationPeer(Controls::Primitives::ScrollBar const& value) { owner = value; }

    ScrollBarAutomationPeer::Type ScrollBarAutomationPeer::GetAutomationControlTypeCore() { return Type::ScrollBar; }

    hstring ScrollBarAutomationPeer::GetClassNameCore() { return L"ScrollBar"; }

    hstring ScrollBarAutomationPeer::GetNameCore()
    {
            auto name = RangeBaseAutomationPeer::GetNameCore();
            if (!name.empty()) return name;
            return GetOrientationCore() == AutomationOrientation::Horizontal ?
                mux::runtime::localized_string(5282, L"Horizontal") : mux::runtime::localized_string(5281, L"Vertical");
        }

    bool ScrollBarAutomationPeer::IsContentElementCore() { return false; }

    ScrollBarAutomationPeer::Point ScrollBarAutomationPeer::GetClickablePointCore() { return { NAN, NAN }; }

    AutomationOrientation ScrollBarAutomationPeer::GetOrientationCore()
    {
            return Range().as<Controls::Primitives::ScrollBar>().Orientation() == Controls::Orientation::Horizontal ?
                AutomationOrientation::Horizontal : AutomationOrientation::Vertical;
        }
}
