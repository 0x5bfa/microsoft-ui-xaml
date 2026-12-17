// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePicker.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/PickerParts.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePicker : generated::DatePickerT<DatePicker>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        using Reference = winrt::Windows::Foundation::IReference<Value>;
        DatePicker();
        static Value DefaultMinYear();
        static Value DefaultMaxYear();
        static hstring DefaultCalendarIdentifier();
        static hstring DefaultDayFormat();
        static hstring DefaultMonthFormat();
        static hstring DefaultYearFormat();
        static bool DefaultDayVisible();
        static bool DefaultMonthVisible();
        static bool DefaultYearVisible();
        static Controls::Orientation DefaultOrientation();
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
