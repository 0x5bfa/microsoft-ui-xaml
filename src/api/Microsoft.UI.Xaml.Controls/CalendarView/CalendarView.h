// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <array>
#include <winrt/Windows.Globalization.h>
#include "Controls.CalendarView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CalendarView : generated::CalendarViewT<CalendarView>
    {
        using Date = winrt::Windows::Foundation::DateTime;
        using Dates = std::vector<Date>;
        using Mode = Controls::CalendarViewDisplayMode;
        using PanelType = Primitives::CalendarPanel;
        using FontWeightValue = winrt::Windows::UI::Text::FontWeight;
        using Day = Controls::CalendarViewDayItem;
        CalendarView();
        static Date DefaultMinDate();
        static Date DefaultMaxDate();
        static hstring DefaultCalendarIdentifier() { return L"GregorianCalendar"; }
        static bool DefaultIsTodayHighlighted() { return true; }
        static bool DefaultIsOutOfScopeEnabled() { return true; }
        static int32_t DefaultNumberOfWeeksInView() { return 6; }
        static Controls::CalendarViewSelectionMode DefaultSelectionMode() { return Controls::CalendarViewSelectionMode::Single; }
        static double DefaultDayItemFontSize() { return 14; }
        static double DefaultMonthYearItemFontSize() { return 14; }
        static double DefaultFirstOfMonthLabelFontSize() { return 10; }
        static double DefaultFirstOfYearDecadeLabelFontSize() { return 10; }
        static FontWeightValue DefaultDayItemFontWeight() { return { 400 }; }
        static FontWeightValue DefaultMonthYearItemFontWeight() { return { 400 }; }
        static FontWeightValue DefaultFirstOfMonthLabelFontWeight() { return { 400 }; }
        static FontWeightValue DefaultFirstOfYearDecadeLabelFontWeight() { return { 400 }; }
        static FontWeightValue DefaultTodayFontWeight() { return { 600 }; }
        static Xaml::HorizontalAlignment DefaultHorizontalDayItemAlignment() { return Xaml::HorizontalAlignment::Center; }
        static Xaml::VerticalAlignment DefaultVerticalDayItemAlignment() { return Xaml::VerticalAlignment::Center; }
        static Xaml::HorizontalAlignment DefaultHorizontalFirstOfMonthLabelAlignment() { return Xaml::HorizontalAlignment::Center; }
        static Xaml::Thickness DefaultCalendarItemBorderThickness() { return { 2, 2, 2, 2 }; }

        void SetDisplayDate(Date const&);
        void SetYearDecadeDisplayDimensions(int32_t columns, int32_t rows);
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        Peer OnCreateAutomationPeer() override;
        Size ArrangeOverride(Size const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;

        struct Cell
        {
            Date date;
            weak_ref<Controls::Control> control;
            int slot;
            bool today, outside;
        };
        std::vector<Cell> cells;
        std::array<weak_ref<Controls::TextBlock>, 7> weekdays;
        std::array<weak_ref<Controls::Button>, 3> buttons;
        int columns{ 7 }, rows{ 6 };
        bool same_day(Date, Date);
        bool selected(Date);
        Day day_item(Date);
        void activate(Date, Xaml::FocusState);
        void blackout(Date);
        void selection_changed(Dates const& before, Dates const& after);
        void validate_selection(Dates const& dates);
        void focus_date(Date);
        void on_focus(Date);
        hstring formatted(Date, hstring const&);
        Peer row_header(Date);
        Controls::ScrollViewer active_viewer() { return viewers[int(DisplayMode())].get(); }

    private:
        void change_scope(int);
        void scroll_rows(Controls::ScrollViewer const&);
        void zoom(int);
        void rebuild();
        void populate();
        void refresh_items();
        void prepare() override;
        void update_weekdays();
        using RetainedDays = std::map<Date, Day>;
        std::vector<Day> recycle(RetainedDays const& retained = {});
        bool changing(Day const&, bool);
        void process_phases();
        void advance_phase();
        uint64_t generation{};
        void selection_automation(Dates const&, Dates const&);
        void install_item_peer(Xaml::FrameworkElement const&, bool header);
        void install_scroll_peer(Controls::ScrollViewer const&);
        mux::runtime::tracker_ref<Peer> currentHeader{ tracking }, previousHeader{ tracking };
        using ChangingArgs = Controls::CalendarViewDayItemChangingEventArgs;
        using Pending = std::unique_ptr<mux::runtime::tracker_ref<ChangingArgs>>;
        std::vector<Pending> pending;
        std::array<weak_ref<PanelType>, 3> panels;
        std::array<weak_ref<Controls::ScrollViewer>, 3> viewers;
        std::array<event_token, 3> clicks{}, scrollTokens{};
        int topRow{}, totalRows{}, leadingDays{};
        float rowHeight{};
        std::optional<int> scrollRow;
        bool adjusting{}, alignToRow{};
        weak_ref<PanelType> week;
        Date display{ winrt::clock::now() }, today{ display }, firstScope{}, lastScope{};
        hstring timeZone;
        int yearColumns{ 4 }, yearRows{ 4 };
        bool generating{}, again{}, queued{}, processing{};
    };
}
