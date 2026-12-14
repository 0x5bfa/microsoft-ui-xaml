// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CalendarViewDayItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CalendarViewDayItem : generated::CalendarViewDayItemT<CalendarViewDayItem>
    {
        using Color = winrt::Windows::UI::Color;
        using Colors = winrt::Windows::Foundation::Collections::IIterable<Color>;
        void SetDensityColors(Colors const&);
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnTapped(Input::TappedRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void paint(Surface&, Rect const&, double) override;
        void update_state(bool) override;
        void refresh();
        void prepare_day(Controls::CalendarView const&, winrt::Windows::Foundation::DateTime,
            hstring const& day, hstring const& group);
        weak_ref<Controls::CalendarView> calendar;
        bool selected{}, today{}, outside{};

    private:
        hstring text, label;
        weak_ref<Controls::TextBlock> number, caption;
        bool over{}, pressed{}, keyboard{};
        std::vector<Color> density;
    };
}
