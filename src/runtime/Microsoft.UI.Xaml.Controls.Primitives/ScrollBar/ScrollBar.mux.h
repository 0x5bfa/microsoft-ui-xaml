// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ScrollBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollBar : generated::ScrollBarT<ScrollBar>
    {
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        Size ArrangeOverride(Size const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void update_state(bool) override;

    private:
        struct Parts
        {
            weak_ref<Element> root, panning, indicator;
            weak_ref<Primitives::Thumb> thumb;
            Primitives::Thumb::DragStarted_revoker started;
            Primitives::Thumb::DragDelta_revoker delta;
            Primitives::Thumb::DragCompleted_revoker completed;
            weak_ref<Primitives::RepeatButton> buttons[4];
            Primitives::ButtonBase::Click_revoker clicks[4];
        } horizontal, vertical;
        void attach(Parts&, hstring const&);
        void track(Size);
        void change(ScrollEventType, double);
        void step(ScrollEventType);
        double travel{}, dragValue{};
        bool over{};
    };
}
