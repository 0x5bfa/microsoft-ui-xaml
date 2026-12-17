// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "media/audio/ElementSoundPlayer/ElementSoundPlayer.h"
#include "controls/Button/Button.h"
#include "controls/Button/ButtonBase/ButtonBase.h"
#include "controls/ContentControl/ContentControl.h"
#include "controls/Control/Control.h"
#include "automation/peers/AutomationPeer/AutomationPeer.h"
#include "controls/Button/ButtonAutomationPeer/ButtonAutomationPeer.h"
#include "framework/RoutedEvent/RoutedEventArgs/RoutedEventArgs.h"
#include "input/PointerRoutedEventArgs/PointerRoutedEventArgs.h"
#include "framework/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"
#include "input/XamlUICommand/CommandBindings.h"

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
#include "controls/Button/ButtonBase/ButtonBase.cpp"
#undef WINUI_XAML_BUTTON
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;

#define WINUI_XAML_BUTTON
#include "controls/Button/ButtonAutomationPeer/ButtonAutomationPeer.cpp"
#undef WINUI_XAML_BUTTON
}
