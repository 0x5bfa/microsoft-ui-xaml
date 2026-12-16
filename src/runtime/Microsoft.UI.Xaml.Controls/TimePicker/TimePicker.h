// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TimePicker.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerParts.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TimePicker : generated::TimePickerT<TimePicker>
    {
        using Value = winrt::Windows::Foundation::TimeSpan;
        using Reference = winrt::Windows::Foundation::IReference<Value>;
        static hstring DefaultClockIdentifier();
        static int32_t DefaultMinuteIncrement() { return 1; }
        static Value DefaultTime() { return Value{ -1 }; }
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
