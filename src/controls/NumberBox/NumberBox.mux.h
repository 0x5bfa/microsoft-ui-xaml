// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Globalization.NumberFormatting.h>
#include "Controls.NumberBox.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NumberBox : generated::NumberBoxT<NumberBox>
    {
        using Formatter = winrt::Windows::Globalization::NumberFormatting::INumberFormatter2;
        using Button = Primitives::ButtonBase;
        using Placement = Controls::NumberBoxSpinButtonPlacementMode;
        static double DefaultMinimum() { return -std::numeric_limits<double>::max(); }
        static double DefaultMaximum() { return std::numeric_limits<double>::max(); }
        static double DefaultValue() { return std::numeric_limits<double>::quiet_NaN(); }
        static double DefaultSmallChange() { return 1; }
        static double DefaultLargeChange() { return 10; }
        static auto DefaultTextAlignment() { return Xaml::TextAlignment::Left; }
        static void ValidateNumberFormatter(Formatter const&);
        Object initial(Property const&) override;
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        void changing_root(bool) override;
    private:
        void sync_editor();
        void coerce();
        void format();
        void validate();
        void step(double);
        void show_spin(bool);
        void detach();
        void wire(Button const&, bool);
        void accessibility();
        bool changingValue{}, changingText{}, focused{};
        weak_ref<Controls::TextBox> editor;
        weak_ref<Primitives::Popup> popup;
        mux::runtime::tracker_ref<Controls::Flyout> flyout{ tracking };
        mux::runtime::tracker_ref<Formatter> defaultFormatter{ tracking };
        mux::runtime::tracker_ref<Input::InputScope> scope{ tracking };
        std::vector<std::pair<weak_ref<Button>, event_token>> buttons;
        event_token preview{};
    };
}
