// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Phone/Phone.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListPickerFlyout/ListPickerFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"

namespace mux::runtime::phone
{
    namespace controls = xaml::Controls;
    namespace picking = controls::implementation::picking;
    using Base = controls::Primitives::PickerFlyoutBase;

    static void configure(controls::Control const& source, Base const& picker,
        controls::LightDismissOverlayMode overlay, uint32_t id, wchar_t const* fallback)
    {
        auto title = Base::GetTitle(source);
        if (title.empty()) title = localized_string(id, fallback, StringTable::Phone);
        Base::SetTitle(picker, title);
        picker.LightDismissOverlayMode(overlay);
        picker.ElementSoundMode(xaml::implementation::ElementSoundPlayer::effective_mode(source));
    }

    wf::IAsyncOperation<wf::IReference<wf::DateTime>> XamlControlsGetDatePickerSelection(
        controls::DatePicker const& source, xaml::FrameworkElement const& target)
    {
        auto [low, high] = picking::year_range(picking::calendar(source.CalendarIdentifier()), source.MinYear(), source.MaxYear());
        if (low > high) return nullptr;
        controls::DatePickerFlyout picker;
        configure(source, picker, source.LightDismissOverlayMode(), 5030, L"CHOOSE A DATE");
        picker.CalendarIdentifier(source.CalendarIdentifier());
        picker.MinYear(low);
        picker.MaxYear(high);
        picker.DayVisible(source.DayVisible());
        picker.MonthVisible(source.MonthVisible());
        picker.YearVisible(source.YearVisible());
        picker.DayFormat(source.DayFormat());
        picker.MonthFormat(source.MonthFormat());
        picker.YearFormat(source.YearFormat());
        auto selected = source.SelectedDate();
        picker.Date(std::clamp(selected ? selected.Value() : winrt::clock::now(), low, high));
        return picker.ShowAtAsync(target);
    }

    wf::IAsyncOperation<wf::IReference<wf::TimeSpan>> XamlControlsGetTimePickerSelection(
        controls::TimePicker const& source, xaml::FrameworkElement const& target)
    {
        controls::TimePickerFlyout picker;
        configure(source, picker, source.LightDismissOverlayMode(), 5031, L"CHOOSE A TIME");
        picker.ClockIdentifier(source.ClockIdentifier());
        picker.MinuteIncrement(source.MinuteIncrement());
        if (auto selected = source.SelectedTime()) picker.Time(selected.Value());
        return picker.ShowAtAsync(target);
    }

    wf::IAsyncOperation<int32_t> XamlControlsGetListPickerSelection(controls::ComboBox const& source)
    {
        auto picker = winrt::make_self<controls::implementation::ListPickerFlyout>();
        auto items = source.Items();
        std::vector<Object> values;
        values.reserve(items.Size());
        for (auto const& item : items)
        {
            auto container = item.try_as<controls::ComboBoxItem>();
            values.push_back(container ? container.Content() : item);
        }
        auto shadow = winrt::make<ObjectVector<Object>>();
        shadow.ReplaceAll(values);
        picker->ItemsSource(shadow);
        picker->ItemTemplate(source.ItemTemplate());
        picker->DisplayMemberPath(source.DisplayMemberPath());
        picker->SelectedValuePath(source.SelectedValuePath());
        picker->SelectionMode(controls::ListPickerFlyoutSelectionMode::Single);
        picker->SelectedIndex(source.SelectedIndex());
        if (auto title = Base::GetTitle(source); !title.empty())
            Base::SetTitle(picker.as<xaml::DependencyObject>(), title);
        picker->LightDismissOverlayMode(source.LightDismissOverlayMode());
        picker->ElementSoundMode(xaml::implementation::ElementSoundPlayer::effective_mode(source));
        return picker->show_index(source);
    }
}
