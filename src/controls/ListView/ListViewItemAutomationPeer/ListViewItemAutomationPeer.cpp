// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LISTVIEWBASEAUTOMATIONPEER)
    AutomationPeer::Object ListViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto result = list_pattern(pattern, Owner())) return result;
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }
#else
#include "Automation.Peers.ListViewItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListViewItemAutomationPeer::ListViewItemAutomationPeer(Controls::ListViewItem const& value) { owner = value; }

    hstring ListViewItemAutomationPeer::GetClassNameCore() { return L"ListViewItem"; }

    ListViewItemAutomationPeer::Type ListViewItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }
}
#endif
