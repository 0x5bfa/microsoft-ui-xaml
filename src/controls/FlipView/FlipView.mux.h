// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FlipView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FlipView : generated::FlipViewT<FlipView>
    {
        static bool DefaultUseTouchAnimationsForAllNavigation() { return true; }
        Peer OnCreateAutomationPeer() override;
        bool IsItemItsOwnContainerOverride(Object const& item) override { return !!item.try_as<Controls::FlipViewItem>(); }
        Container GetContainerForItemOverride() override { return Controls::FlipViewItem{}; }
        void replaced(Property const&, Object const&, Object const&) override;
        void PrepareContainerForItemOverride(Container const&, Object const&) override;
        void ClearContainerForItemOverride(Container const&, Object const&) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void items_changed(Change const&) override;
        void selection_changed(int32_t, int32_t) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const& e) override { OnPointerCaptureLost(e); }
        void OnManipulationCompleted(Input::ManipulationCompletedRoutedEventArgs const&) override;
        void update_state(bool) override;
        bool vertical();
        Primitives::ButtonBase navigation_button(bool next);
    private:
        void show_buttons();
        void resize_page(Element const&);
        void animation_tick();
        void stop_animation();
        bool move_page(int32_t index, Xaml::FocusState);
        void align_page(bool animate);
        void scrolled();
        weak_ref<Controls::ScrollViewer> viewer;
        weak_ref<Primitives::ButtonBase> buttons[4];
        event_token clicks[4]{}, viewToken{};
        UI::Dispatching::DispatcherQueueTimer hideTimer{ nullptr };
        UI::Dispatching::DispatcherQueueTimer animationTimer{ nullptr };
        std::chrono::steady_clock::time_point animationStart;
        double animationFrom{}, animationTo{}, panStart{}, panOffset{};
        std::optional<uint32_t> contact;
        Size pageSize{ INFINITY, INFINITY };
        uint64_t wheelTime{};
        int32_t wheelDirection{};
        bool show{}, aligning{};
    };
}
