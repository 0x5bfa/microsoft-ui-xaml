// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ColorPickerSlider.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ColorPicker/ColorHelpers.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ColorPickerSlider : generated::ColorPickerSliderT<ColorPickerSlider>
    {
        ColorPickerSlider();
        static Controls::ColorPickerHsvChannel DefaultColorChannel() { return Controls::ColorPickerHsvChannel::Value; }
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;

        Controls::ColorPicker GetParentColorPicker();
        void picker_color(colorpicker::Hsv hsv);

    private:
        colorpicker::Hsv current(Controls::ColorPicker const&);
        hstring GetToolTipString();
        void refresh_tip();
        weak_ref<Controls::ToolTip> tip;
        std::optional<colorpicker::Hsv> pickerHsv;
    };
}
