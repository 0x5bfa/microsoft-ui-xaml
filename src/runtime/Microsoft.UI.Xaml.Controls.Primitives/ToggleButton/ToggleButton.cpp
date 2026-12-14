// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ToggleButton/ToggleButton.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ToggleButtonAutomationPeer/ToggleButtonAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    Object ToggleButton::initial(Property const& key)
    {
        if (&key == &IsCheckedDescriptor) return box_value(false);
        return ButtonBase::initial(key);
    }

    void ToggleButton::OnToggle()
    {
        auto current = IsChecked();
        if (current && current.Value() && IsThreeState()) IsChecked(nullptr);
        else IsChecked(current && !current.Value());
    }

    void ToggleButton::invoke()
    {
        if (!enabled()) return;
        overridable().OnToggle();
        ButtonBase::invoke();
    }

    void ToggleButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        ButtonBase::replaced(key, old, next);
        if (&key != &IsCheckedDescriptor) return;
        auto value = IsChecked();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        raise<Xaml::RoutedEventHandler>(!value ? L"Microsoft.UI.Xaml.Controls.Primitives.ToggleButton.Indeterminate" :
            value.Value() ? L"Microsoft.UI.Xaml.Controls.Primitives.ToggleButton.Checked" :
            L"Microsoft.UI.Xaml.Controls.Primitives.ToggleButton.Unchecked", self(), args.as<Xaml::RoutedEventArgs>());
    }

    ToggleButton::Peer ToggleButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::ToggleButtonAutomationPeer(self().as<Primitives::ToggleButton>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;

    AutomationPeer::Object ToggleButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        return pattern == Pattern::Toggle ? get_strong().as<Object>() : nullptr;
    }

    Automation::ToggleState ToggleButtonAutomationPeer::ToggleState()
    {
        auto checked = Owner().as<Controls::Primitives::ToggleButton>().IsChecked();
        return !checked ? Automation::ToggleState::Indeterminate :
            checked.Value() ? Automation::ToggleState::On : Automation::ToggleState::Off;
    }

    void ToggleButtonAutomationPeer::Toggle()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Node::node(Owner()).invoke();
    }
}
