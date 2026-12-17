// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ToggleButton/ToggleButton.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleButtonAutomationPeer/ToggleButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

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

#define WINUI_XAML_TOGGLEBUTTON
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ToggleButtonAutomationPeer/ToggleButtonAutomationPeer.cpp"
#undef WINUI_XAML_TOGGLEBUTTON
}
