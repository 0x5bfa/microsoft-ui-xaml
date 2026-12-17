// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerFlyoutPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/PickerFlyoutBase/PickerFlyoutBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TimePicker/TimePickedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerFlyout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerFlyoutPresenter.h"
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
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerFlyout.cpp"
#undef WINUI_XAML_DATETIMEPICKERS

#define WINUI_XAML_DATETIMEPICKERS
#include "xaml/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerFlyout.cpp"
#undef WINUI_XAML_DATETIMEPICKERS
}
