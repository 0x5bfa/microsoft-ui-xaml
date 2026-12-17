// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.CalendarViewSelectedDatesChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CalendarViewSelectedDatesChangedEventArgs::CalendarViewSelectedDatesChangedEventArgs(std::vector<Date> inserted, std::vector<Date> erased) :
            added(single_threaded_vector<Date>(std::move(inserted)).GetView()),
            removed(single_threaded_vector<Date>(std::move(erased)).GetView()) {}

    CalendarViewSelectedDatesChangedEventArgs::View CalendarViewSelectedDatesChangedEventArgs::AddedDates() const { return added; }

    CalendarViewSelectedDatesChangedEventArgs::View CalendarViewSelectedDatesChangedEventArgs::RemovedDates() const { return removed; }
}
