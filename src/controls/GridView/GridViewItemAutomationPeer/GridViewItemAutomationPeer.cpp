// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWBASEAUTOMATIONPEER)
    AutomationPeer::Object GridViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto result = list_pattern(pattern, Owner())) return result;
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }
#else
#include "Automation.Peers.GridViewItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    GridViewItemAutomationPeer::GridViewItemAutomationPeer(Controls::GridViewItem const& value) { owner = value; }

    hstring GridViewItemAutomationPeer::GetClassNameCore() { return L"GridViewItem"; }

    GridViewItemAutomationPeer::Type GridViewItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }
}
#endif
