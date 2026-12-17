// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Button/Button.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ButtonAutomationPeer/ButtonAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Input/PointerRoutedEventArgs/PointerRoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Input/XamlUICommand/CommandBindings.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using namespace winrt::Windows::Foundation;

    void Button::clicked() { if (auto flyout = Flyout(); flyout && flyout != dismissedFlyout.get()) flyout.ShowAt(element()); }

    void Button::with_pointer_flyout(Input::PointerRoutedEventArgs const& args, PointerAction action)
    {
        struct Restore
        {
            weak_ref<Primitives::FlyoutBase>& value;
            weak_ref<Primitives::FlyoutBase> previous;
            ~Restore() { value = std::move(previous); }
        } restore{ dismissedFlyout, std::exchange(dismissedFlyout,
            get_self<Input::implementation::PointerRoutedEventArgs>(args)->dismissedFlyout) };
        if (action == PointerAction::Enter) ButtonBase::OnPointerEntered(args);
        else if (action == PointerAction::Down) ButtonBase::OnPointerPressed(args);
        else ButtonBase::OnPointerReleased(args);
    }

    void Button::OnPointerEntered(Input::PointerRoutedEventArgs const& args) { with_pointer_flyout(args, PointerAction::Enter); }
    void Button::OnPointerPressed(Input::PointerRoutedEventArgs const& args) { with_pointer_flyout(args, PointerAction::Down); }
    void Button::OnPointerReleased(Input::PointerRoutedEventArgs const& args) { with_pointer_flyout(args, PointerAction::Up); }

    Button::Peer Button::OnCreateAutomationPeer()
    {
        return Automation::Peers::ButtonAutomationPeer(self().as<Controls::Button>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

#define WINUI_XAML_BUTTON
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.cpp"
#undef WINUI_XAML_BUTTON
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;

#define WINUI_XAML_BUTTON
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ButtonAutomationPeer/ButtonAutomationPeer.cpp"
#undef WINUI_XAML_BUTTON
}
