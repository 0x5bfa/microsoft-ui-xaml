// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarViewSelectedDatesChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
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

#define WINUI_XAML_FROM_CALENDARSELECTION
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.cpp"
#undef WINUI_XAML_FROM_CALENDARSELECTION
}
