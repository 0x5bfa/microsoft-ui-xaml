// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Globalization.h>
#include "Controls.CalendarDatePicker.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CalendarDatePicker : generated::CalendarDatePickerT<CalendarDatePicker>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        using Reference = winrt::Windows::Foundation::IReference<Value>;
        using Popup = Primitives::FlyoutBase;
        static Value DefaultMinDate();
        static Value DefaultMaxDate();
        static hstring DefaultCalendarIdentifier() { return L"GregorianCalendar"; }
        static bool DefaultIsTodayHighlighted() { return true; }
        static bool DefaultIsOutOfScopeEnabled() { return true; }
        static hstring DefaultPlaceholderText();
        void SetDisplayDate(Value const&);
        void SetYearDecadeDisplayDimensions(int32_t columns, int32_t rows);
        hstring formatted();
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnTapped(Input::TappedRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void loaded(bool, bool) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool transitions) override;

    private:
        void connect_calendar();
        void disconnect_calendar();
        void configure(Property const* changed = nullptr);
        void visibility();
        void sync();
        bool inside(Object const&);
        using Event = winrt::Windows::Foundation::EventHandler<Object>;
        mux::runtime::tracker_ref<Popup> popup{ tracking };
        mux::runtime::tracker_ref<Controls::CalendarView> calendar{ tracking };
        weak_ref<Controls::Grid> target;
        weak_ref<Controls::StackPanel> layout;
        weak_ref<Controls::TextBlock> dateLabel;
        weak_ref<Controls::ContentPresenter> headerPart, description;
        event_token opened{}, closed{}, selection{}, changing{};
        std::optional<Value> display;
        std::optional<std::pair<int32_t, int32_t>> dimensions;
        bool synchronizing{}, over{}, pressed{};
    };
}
