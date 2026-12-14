// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Button.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Button : generated::ButtonT<Button>
    {
        Peer OnCreateAutomationPeer() override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void clicked() override;
        winrt::weak_ref<Controls::Primitives::FlyoutBase> dismissedFlyout;
        void with_pointer_flyout(Input::PointerRoutedEventArgs const&, mux::runtime::PointerAction);
    };
}
