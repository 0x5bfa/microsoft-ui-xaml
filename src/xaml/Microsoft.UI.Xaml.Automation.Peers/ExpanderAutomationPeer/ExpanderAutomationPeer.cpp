// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ExpanderAutomationPeer/ExpanderAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ExpanderAutomationPeer::Object ExpanderAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::ExpandCollapse ? get_strong().as<Object>() :
            FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    ExpanderAutomationPeer::Peer ExpanderAutomationPeer::TogglePeer()
    {
        for (auto const& child : FrameworkElementAutomationPeer::GetChildrenCore())
            if (child.GetAutomationId() == L"ExpanderToggleButton") return child;
        return nullptr;
    }

    bool ExpanderAutomationPeer::HasKeyboardFocusCore()
    {
        auto toggle = TogglePeer();
        return toggle && toggle.HasKeyboardFocus();
    }

    bool ExpanderAutomationPeer::IsKeyboardFocusableCore()
    {
        auto toggle = TogglePeer();
        return toggle && toggle.IsKeyboardFocusable();
    }

    ExpanderAutomationPeer::Peer ExpanderAutomationPeer::GetPeerFromPointCore(Point const& point)
    {
        if (auto toggle = TogglePeer())
        {
            toggle.SetFocus();
            return toggle;
        }
        return FrameworkElementAutomationPeer::GetPeerFromPointCore(point);
    }

    collections::IVector<ExpanderAutomationPeer::Peer> ExpanderAutomationPeer::GetChildrenCore()
    {
        // The toggle redirects events to the expander. Expose only its header children.
        auto result = single_threaded_vector<Peer>();
        for (auto const& child : FrameworkElementAutomationPeer::GetChildrenCore())
        {
            if (child.GetAutomationId() != L"ExpanderToggleButton") result.Append(child);
            else if (auto header = child.GetChildren())
                for (auto const& item : header) result.Append(item);
        }
        return result;
    }

    Automation::ExpandCollapseState ExpanderAutomationPeer::ExpandCollapseState()
    {
        auto value = Owner().try_as<Controls::Expander>();
        return value && value.IsExpanded() ? Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void ExpanderAutomationPeer::Expand()
    {
        if (auto value = Owner().try_as<Controls::Expander>()) value.IsExpanded(true);
    }

    void ExpanderAutomationPeer::Collapse()
    {
        if (auto value = Owner().try_as<Controls::Expander>()) value.IsExpanded(false);
    }

    ExpanderAutomationPeer::ExpanderAutomationPeer(Controls::Expander const& value) { owner = value; }

    ExpanderAutomationPeer::Type ExpanderAutomationPeer::GetAutomationControlTypeCore() { return Type::Button; }

    hstring ExpanderAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::Expander>()); }
}
