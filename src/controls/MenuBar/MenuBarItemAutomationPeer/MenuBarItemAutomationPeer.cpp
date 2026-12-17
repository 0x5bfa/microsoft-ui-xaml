// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUBARITEM)
    hstring MenuBarItemAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (name.empty()) if (auto item = Owner().try_as<Controls::MenuBarItem>()) return item.Title();
        return name;
    }

    AutomationPeer::Object MenuBarItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Invoke || pattern == Pattern::ExpandCollapse) return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Automation::ExpandCollapseState MenuBarItemAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::MenuBarItem>();
        return item && get_self<Item>(item)->is_open() ?
            Automation::ExpandCollapseState::Expanded : Automation::ExpandCollapseState::Collapsed;
    }

    void MenuBarItemAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        get_self<Item>(Owner().as<Controls::MenuBarItem>())->invoke();
    }

    void MenuBarItemAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        get_self<Item>(Owner().as<Controls::MenuBarItem>())->open();
    }

    void MenuBarItemAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::MenuBarItem>()) get_self<Item>(item)->close();
    }
#else
#include "Automation.Peers.MenuBarItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    MenuBarItemAutomationPeer::MenuBarItemAutomationPeer(Controls::MenuBarItem const& value) { owner = value; }

    MenuBarItemAutomationPeer::Type MenuBarItemAutomationPeer::GetAutomationControlTypeCore() { return Type::MenuItem; }
}
#endif
