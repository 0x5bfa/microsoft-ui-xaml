// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/ResourceLoader/strings/Strings.h"
#include "controls/DatePicker/DatePickedEventArgs.h"
#include "controls/DatePicker/DatePickerFlyout.h"
#include "controls/DatePicker/DatePickerFlyoutPresenter.h"
#include "controls/PickerFlyout/PickerFlyoutBase/PickerFlyoutBase.h"
#include "controls/TimePicker/TimePickedEventArgs.h"
#include "controls/TimePicker/TimePickerFlyout.h"
#include "controls/TimePicker/TimePickerFlyoutPresenter.h"
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Globalization.DateTimeFormatting.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Calendar = winrt::Windows::Globalization::Calendar;
    using Formatter = winrt::Windows::Globalization::DateTimeFormatting::DateTimeFormatter;
    using Picker = Primitives::implementation::PickerFlyoutBase;

    static auto year_limit(int delta)
    {
        Calendar calendar;
        calendar.SetToNow();
        calendar.AddYears(delta);
        return calendar.GetDateTime();
    }

#define WINUI_XAML_DATETIMEPICKERS
#include "controls/DatePicker/DatePickerFlyout.cpp"
#undef WINUI_XAML_DATETIMEPICKERS

#define WINUI_XAML_DATETIMEPICKERS
#include "controls/TimePicker/TimePickerFlyout.cpp"
#undef WINUI_XAML_DATETIMEPICKERS
}
