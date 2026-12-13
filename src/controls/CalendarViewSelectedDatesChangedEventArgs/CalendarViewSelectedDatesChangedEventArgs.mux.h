// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CalendarViewSelectedDatesChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CalendarViewSelectedDatesChangedEventArgs :
        CalendarViewSelectedDatesChangedEventArgsT<CalendarViewSelectedDatesChangedEventArgs>
    {
        using Date = winrt::Windows::Foundation::DateTime;
        using View = winrt::Windows::Foundation::Collections::IVectorView<Date>;
        CalendarViewSelectedDatesChangedEventArgs(std::vector<Date> inserted, std::vector<Date> erased) :
            added(single_threaded_vector<Date>(std::move(inserted)).GetView()),
            removed(single_threaded_vector<Date>(std::move(erased)).GetView()) {}

        View AddedDates() const { return added; }
        View RemovedDates() const { return removed; }

    private:
        View const added, removed;
    };
}
