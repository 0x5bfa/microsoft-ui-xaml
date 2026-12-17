// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_FLIPVIEW)
    void FlipViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (auto view = selector.get().try_as<Controls::FlipView>())
            get_self<FlipView>(view)->OnKeyDown(args);
    }

    void FlipViewItem::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if (auto view = selector.get().try_as<Controls::FlipView>())
            get_self<FlipView>(view)->OnPointerWheelChanged(args);
    }

    void FlipViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch)
        {
            if (auto view = selector.get().try_as<Controls::FlipView>(); view && IsEnabled())
                get_self<FlipView>(view)->OnPointerPressed(args);
            return;
        }
        SelectorItem::OnPointerPressed(args);
    }
#else
#include "Controls.FlipViewItem.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    FlipViewItem::Peer FlipViewItem::OnCreateAutomationPeer()
    {
            return Automation::Peers::FlipViewItemAutomationPeer(self().as<Controls::FlipViewItem>());
        }

    void FlipViewItem::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
            if (pressed && IsEnabled()) Focus(Xaml::FocusState::Pointer);
            SelectorItem::OnPointerReleased(e);
        }
}
#endif
