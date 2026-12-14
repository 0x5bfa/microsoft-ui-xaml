// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarView/CalendarViewSelectedDatesChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
#include "Controls.Primitives.CalendarViewTemplateSettings.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace wc = winrt::Windows::Foundation::Collections;
        using Date = CalendarView::Date;
        using Dates = CalendarView::Dates;
        using Change = wc::CollectionChange;
        using Observer = wc::VectorChangedEventHandler<Date>;

        // A calendar compares local civil days, including on days with a clock
        // transition. The public vector still preserves every original timestamp.
        int day_key(picking::Calendar const& calendar, Date date)
        {
            calendar.SetDateTime(date);
            return (calendar.Year() * 100 + calendar.Month()) * 100 + calendar.Day();
        }

        struct DatesChanged : implements<DatesChanged, wc::IVectorChangedEventArgs>
        {
            DatesChanged(Change action, uint32_t index) : action(action), index(index) {}
            Change CollectionChange() const { return action; }
            uint32_t Index() const { return index; }

        private:
            Change action;
            uint32_t index;
        };

        struct SelectedDatesVector : mux::runtime::Tracked<SelectedDatesVector, implements<SelectedDatesVector,
            wc::IVector<Date>, wc::IIterable<Date>, wc::IObservableVector<Date>,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
        {
            explicit SelectedDatesVector(weak_ref<CalendarView> const& owner) : calendar(owner) {}
            uint32_t Size() const { tracking.check_thread(); return uint32_t(values.size()); }
            Date GetAt(uint32_t index) const
            {
                if (index >= Size()) throw hresult_out_of_bounds();
                return values[index];
            }
            wc::IVectorView<Date> GetView() const
            {
                tracking.check_thread();
                return single_threaded_vector<Date>(Dates(values)).GetView();
            }
            auto First() const { return GetView().First(); }
            uint32_t GetMany(uint32_t index, array_view<Date> result) const { return GetView().GetMany(index, result); }
            bool IndexOf(Date const& date, uint32_t& index) const
            {
                tracking.check_thread();
                auto clock = picking::calendar(L"GregorianCalendar");
                int key = day_key(clock, date);
                for (index = 0; index < values.size(); ++index)
                    if (day_key(clock, values[index]) == key) return true;
                index = 0;
                return false;
            }
            void Append(Date const& date) { InsertAt(Size(), date); }
            void InsertAt(uint32_t index, Date const& date)
            {
                if (index > Size()) throw hresult_out_of_bounds();
                auto next = values;
                next.insert(next.begin() + index, date);
                publish(std::move(next), Change::ItemInserted, index);
            }
            void SetAt(uint32_t index, Date const& date)
            {
                if (index >= Size()) throw hresult_out_of_bounds();
                auto next = values;
                next[index] = date;
                publish(std::move(next), Change::ItemChanged, index);
            }
            void RemoveAt(uint32_t index)
            {
                if (index >= Size()) throw hresult_out_of_bounds();
                auto next = values;
                next.erase(next.begin() + index);
                publish(std::move(next), Change::ItemRemoved, index);
            }
            void RemoveAtEnd() { RemoveAt(Size() - 1); }
            void Clear() { if (Size()) publish({}, Change::Reset, 0); }
            void ReplaceAll(array_view<Date const> dates)
            {
                publish(Dates(dates.begin(), dates.end()), Change::Reset, 0);
            }
            event_token VectorChanged(Observer const& handler)
            {
                tracking.check_thread();
                if (!handler) throw hresult_invalid_argument();
                observers.try_emplace(++lastToken, tracking).first->second.set(handler);
                return { lastToken };
            }
            void VectorChanged(event_token const& token) noexcept { observers.erase(token.value); }

        private:
            void publish(Dates next, Change action, uint32_t index)
            {
                tracking.check_thread();
                auto owner = calendar.get();
                if (owner && (action != Change::ItemRemoved && !next.empty())) owner->validate_selection(next);
                auto before = std::exchange(values, next);
                if (owner) owner->selection_changed(before, next);
                if (observers.empty()) return;
                auto sender = get_strong().as<wc::IObservableVector<Date>>();
                auto args = make<DatesChanged>(action, index);
                int64_t cursor{}, limit = lastToken;
                for (;;)
                {
                    auto it = observers.upper_bound(cursor);
                    if (it == observers.end() || it->first > limit) break;
                    cursor = it->first;
                    it->second.get()(sender, args);
                }
            }
            weak_ref<CalendarView> calendar;
            Dates values;
            int64_t lastToken{};
            std::map<int64_t, mux::runtime::tracker_ref<Observer>> observers;
        };
    }

    CalendarView::CalendarView()
    {
        initialize(SelectedDatesDescriptor, make<SelectedDatesVector>(get_weak()));
        initialize(TemplateSettingsDescriptor, make<Primitives::implementation::CalendarViewTemplateSettings>());
    }

    bool CalendarView::same_day(Date left, Date right)
    {
        if (left == right) return true;
        auto value = picking::calendar(L"GregorianCalendar");
        return day_key(value, left) == day_key(value, right);
    }

    CalendarView::Day CalendarView::day_item(Date date)
    {
        if (DisplayMode() == Mode::Month)
            for (auto const& cell : cells)
                if (same_day(cell.date, date)) return cell.control.get().try_as<Day>();
        return nullptr;
    }

    bool CalendarView::selected(Date date)
    {
        uint32_t index{};
        return SelectedDates().IndexOf(date, index);
    }

    void CalendarView::validate_selection(Dates const& dates)
    {
        auto mode = SelectionMode();
        if (mode == CalendarViewSelectionMode::None || (mode == CalendarViewSelectionMode::Single && dates.size() > 1))
            throw hresult_error(E_FAIL, L"The current selection mode does not allow more dates.");
        for (auto date : dates)
            if (auto item = day_item(date); item && item.IsBlackout())
                throw hresult_error(E_FAIL, L"A blackout date cannot be selected.");
    }

    void CalendarView::blackout(Date date)
    {
        auto selection = SelectedDates();
        if (!selection.Size()) return;
        Dates next;
        for (auto value : selection) if (!same_day(value, date)) next.push_back(value);
        if (next.size() != selection.Size()) selection.ReplaceAll(next);
    }

    void CalendarView::selection_changed(Dates const& before, Dates const& after)
    {
        auto value = picking::calendar(L"GregorianCalendar");
        std::map<int, Date> prior, current;
        for (auto date : before) prior.try_emplace(day_key(value, date), date);
        for (auto date : after) current.try_emplace(day_key(value, date), date);
        Dates added, removed;
        for (auto [day, date] : current) if (!prior.contains(day)) added.push_back(date);
        for (auto [day, date] : prior) if (!current.contains(day)) removed.push_back(date);
        if (added.empty() && removed.empty()) return;
        refresh_items();
        auto args = make<CalendarViewSelectedDatesChangedEventArgs>(added, removed);
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::CalendarView, Controls::CalendarViewSelectedDatesChangedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.CalendarView.SelectedDatesChanged", self().as<Controls::CalendarView>(), args);
        selection_automation(added, removed);
    }

    void CalendarView::activate(Date date, Xaml::FocusState focus)
    {
        if (!IsEnabled()) return;
        Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        if (DisplayMode() != Mode::Month)
        {
            auto previous = picking::calendar(CalendarIdentifier());
            previous.SetDateTime(display);
            auto target = picking::calendar(CalendarIdentifier());
            target.SetDateTime(date);
            if (DisplayMode() == Mode::Decade)
            {
                int month = previous.Month();
                if (target.FirstMonthInThisYear() <= target.LastMonthInThisYear())
                    month = std::clamp(month, target.FirstMonthInThisYear(), target.LastMonthInThisYear());
                target.Month(month);
            }
            target.Day(std::clamp(previous.Day(), target.FirstDayInThisMonth(), target.LastDayInThisMonth()));
            display = target.GetDateTime();
            zoom(-1);
            if (focus == Xaml::FocusState::Keyboard) focus_date(display);
            return;
        }
        if (SelectionMode() == CalendarViewSelectionMode::None) return;
        if (auto item = day_item(date); item && item.IsBlackout()) return;
        display = date;
        if (selected(date)) blackout(date);
        else if (SelectionMode() == CalendarViewSelectionMode::Single) SelectedDates().ReplaceAll({ date });
        else SelectedDates().Append(date);
    }
}
