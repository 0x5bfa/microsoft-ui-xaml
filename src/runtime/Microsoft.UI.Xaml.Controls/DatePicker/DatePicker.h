// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePicker.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerParts.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePicker : generated::DatePickerT<DatePicker>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        using Reference = winrt::Windows::Foundation::IReference<Value>;
        DatePicker();
        static Value DefaultMinYear();
        static Value DefaultMaxYear();
        static hstring DefaultCalendarIdentifier() { return L"GregorianCalendar"; }
        static hstring DefaultDayFormat() { return L"day"; }
        static hstring DefaultMonthFormat() { return L"{month.full}"; }
        static hstring DefaultYearFormat() { return L"year.full"; }
        static bool DefaultDayVisible() { return true; }
        static bool DefaultMonthVisible() { return true; }
        static bool DefaultYearVisible() { return true; }
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Horizontal; }
        void loaded(bool, bool) override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void update_state(bool transitions) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void refresh();
        void select(int field, int index);
        void show();
        picking::Parts parts;
        void cancel_selection();
        mux::runtime::tracker_ref<winrt::Windows::Foundation::IAsyncOperation<Reference>> selection{ tracking };
    };
}
