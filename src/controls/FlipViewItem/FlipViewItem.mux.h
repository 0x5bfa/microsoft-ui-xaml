// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FlipViewItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FlipViewItem : generated::FlipViewItemT<FlipViewItem>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::FlipViewItemAutomationPeer(self().as<Controls::FlipViewItem>());
        }
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const& e) override
        {
            if (pressed && IsEnabled()) Focus(Xaml::FocusState::Pointer);
            SelectorItem::OnPointerReleased(e);
        }
    };
}
