// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SplitButton/SplitButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/DropDownButtonAutomationPeer/DropDownButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/SplitButtonAutomationPeer/SplitButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ToggleSplitButtonAutomationPeer/ToggleSplitButtonAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Expansion = Automation::ExpandCollapseState;
    using Split = Controls::implementation::SplitButton;

    static Expansion state(Controls::Primitives::FlyoutBase const& value)
    {
        return value && value.IsOpen() ? Expansion::Expanded : Expansion::Collapsed;
    }

    static void expand_split(Xaml::UIElement const& owner)
    {
        if (auto item = owner.try_as<Controls::SplitButton>())
        {
            if (!item.IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            get_self<Split>(item)->open();
        }
    }

    static void collapse_split(Xaml::UIElement const& owner)
    {
        if (auto item = owner.try_as<Controls::SplitButton>())
            if (auto value = item.Flyout()) value.Hide();
    }

    static Expansion split_state(Xaml::UIElement const& owner)
    {
        auto item = owner.try_as<Controls::SplitButton>();
        return item ? state(item.Flyout()) : Expansion::Collapsed;
    }

    AutomationPeer::Object DropDownButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse) return get_strong().as<Object>();
        return ButtonAutomationPeer::GetPatternCore(pattern);
    }

    Expansion DropDownButtonAutomationPeer::ExpandCollapseState()
    {
        auto item = Owner().try_as<Controls::DropDownButton>();
        return item ? state(item.Flyout()) : Expansion::Collapsed;
    }

    void DropDownButtonAutomationPeer::Expand()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        auto item = Owner().as<Controls::DropDownButton>();
        if (auto value = item.Flyout()) value.ShowAt(item);
    }

    void DropDownButtonAutomationPeer::Collapse()
    {
        if (auto item = Owner().try_as<Controls::DropDownButton>())
            if (auto value = item.Flyout()) value.Hide();
    }

    AutomationPeer::Object SplitButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse || pattern == Pattern::Invoke) return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Expansion SplitButtonAutomationPeer::ExpandCollapseState() { return split_state(Owner()); }
    void SplitButtonAutomationPeer::Expand() { expand_split(Owner()); }
    void SplitButtonAutomationPeer::Collapse() { collapse_split(Owner()); }

    void SplitButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }

    AutomationPeer::Object ToggleSplitButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse || pattern == Pattern::Toggle) return get_strong().as<Object>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    Expansion ToggleSplitButtonAutomationPeer::ExpandCollapseState() { return split_state(Owner()); }
    void ToggleSplitButtonAutomationPeer::Expand() { expand_split(Owner()); }
    void ToggleSplitButtonAutomationPeer::Collapse() { collapse_split(Owner()); }

    Automation::ToggleState ToggleSplitButtonAutomationPeer::ToggleState()
    {
        auto item = Owner().try_as<Controls::ToggleSplitButton>();
        return item && item.IsChecked() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleSplitButtonAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        auto item = Owner().as<Controls::ToggleSplitButton>();
        item.IsChecked(!item.IsChecked());
    }
}
