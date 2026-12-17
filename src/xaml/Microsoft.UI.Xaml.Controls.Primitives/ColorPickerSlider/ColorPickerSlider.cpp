// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ColorPickerSlider/ColorPickerSlider.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ColorPickerSliderAutomationPeer/ColorPickerSliderAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace colorpicker;
    using Channel = Controls::ColorPickerHsvChannel;
    using SliderPeer = Automation::Peers::implementation::ColorPickerSliderAutomationPeer;

    ColorPickerSlider::ColorPickerSlider()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(L"Microsoft.UI.Xaml.Controls.Slider"));
    }

    ColorPickerSlider::Peer ColorPickerSlider::OnCreateAutomationPeer()
    {
        return make<SliderPeer>(self().as<Primitives::ColorPickerSlider>());
    }

    void ColorPickerSlider::OnApplyTemplate()
    {
        Slider::OnApplyTemplate();
        auto tooltip = GetTemplateChild(L"ToolTip").try_as<Controls::ToolTip>();
        if (!tooltip)
        {
            if (auto thumb = GetTemplateChild(L"HorizontalThumb"))
                tooltip = Controls::ToolTipService::GetToolTip(thumb).try_as<Controls::ToolTip>();
        }
        tip = tooltip;
        if (!Template())
        {
            for (auto part : { L"HorizontalTrackRect", L"HorizontalDecreaseRect", L"VerticalTrackRect", L"VerticalDecreaseRect" })
                if (auto bar = GetTemplateChild(part).try_as<Visual>()) bar.Opacity(0);
        }
        refresh_tip();
    }

    Controls::ColorPicker ColorPickerSlider::GetParentColorPicker()
    {
        for (auto value = visual_parent(); value; value = node(value).visual_parent())
            if (auto picker = value.try_as<Controls::ColorPicker>()) return picker;
        return nullptr;
    }

    void ColorPickerSlider::picker_color(Hsv hsv)
    {
        // Converting back from RGB loses the chosen hue at zero saturation.
        pickerHsv = hsv;
        refresh_tip();
    }

    Hsv ColorPickerSlider::current(Controls::ColorPicker const& picker)
    {
        if (pickerHsv) return *pickerHsv;
        return RgbToHsv(RgbFromColor(picker.Color()));
    }

    void ColorPickerSlider::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = winrt::Windows::System::VirtualKey;
        if (!enabled() || args.Handled()) return;
        if (args.Key() != Key::Left &&
            args.Key() != Key::Right &&
            args.Key() != Key::Up &&
            args.Key() != Key::Down)
        {
            Slider::OnKeyDown(args);
            return;
        }

        Controls::ColorPicker parentColorPicker = GetParentColorPicker();

        if (!parentColorPicker)
        {
            return;
        }

        const bool isControlDown = (UI::Input::InputKeyboardSource::GetKeyStateForCurrentThread(Key::Control) & winrt::Windows::UI::Core::CoreVirtualKeyStates::Down) == winrt::Windows::UI::Core::CoreVirtualKeyStates::Down;

        double minBound = 0;
        double maxBound = 0;

        Hsv currentHsv = current(parentColorPicker);
        double currentAlpha = 0;

        switch (ColorChannel())
        {
        case Controls::ColorPickerHsvChannel::Hue:
            minBound = parentColorPicker.MinHue();
            maxBound = parentColorPicker.MaxHue();
            currentHsv.h = Value();
            break;

        case Controls::ColorPickerHsvChannel::Saturation:
            minBound = parentColorPicker.MinSaturation();
            maxBound = parentColorPicker.MaxSaturation();
            currentHsv.s = Value() / 100;
            break;

        case Controls::ColorPickerHsvChannel::Value:
            minBound = parentColorPicker.MinValue();
            maxBound = parentColorPicker.MaxValue();
            currentHsv.v = Value() / 100;
            break;

        case Controls::ColorPickerHsvChannel::Alpha:
            minBound = 0;
            maxBound = 100;
            currentAlpha = Value() / 100;
            break;

        default:
            throw winrt::hresult_error(E_FAIL);
        }

        maxBound = std::max(minBound, maxBound);
        const bool shouldInvertHorizontalDirection = FlowDirection() == Xaml::FlowDirection::RightToLeft && !IsDirectionReversed();

        const IncrementDirection direction =
            ((args.Key() == Key::Left && !shouldInvertHorizontalDirection)    ||
                (args.Key() == Key::Right && shouldInvertHorizontalDirection) ||
                 args.Key() == Key::Down) ?
            IncrementDirection::Lower :
            IncrementDirection::Higher;

        const IncrementAmount amount = isControlDown ? IncrementAmount::Large : IncrementAmount::Small;

        if (ColorChannel() != Controls::ColorPickerHsvChannel::Alpha)
        {
            currentHsv = IncrementColorChannel(currentHsv, ColorChannel(), direction, amount, false /* shouldWrap */, minBound, maxBound);
        }
        else
        {
            currentAlpha = IncrementAlphaChannel(currentAlpha, direction, amount, false /* shouldWrap */, minBound, maxBound);
        }

        switch (ColorChannel())
        {
        case Controls::ColorPickerHsvChannel::Hue:
            Value(currentHsv.h);
            break;

        case Controls::ColorPickerHsvChannel::Saturation:
            Value(currentHsv.s * 100);
            break;

        case Controls::ColorPickerHsvChannel::Value:
            Value(currentHsv.v * 100);
            break;

        case Controls::ColorPickerHsvChannel::Alpha:
            Value(currentAlpha * 100);
            break;

        default:
            throw hresult_invalid_argument();
        }

        args.Handled(true);
    }

    void ColorPickerSlider::OnGotFocus(Xaml::RoutedEventArgs const&)
    {
        if (auto tooltip = tip.get())
        {
            refresh_tip();
            tooltip.IsEnabled(true);
            tooltip.IsOpen(true);
        }
    }

    void ColorPickerSlider::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        if (auto tooltip = tip.get()) tooltip.IsOpen(false);
    }

    static Hsv with_value(Hsv hsv, Channel channel, double number)
    {
        switch (channel)
        {
        case Channel::Hue: hsv.h = number; break;
        case Channel::Saturation: hsv.s = number / 100.; break;
        case Channel::Value: hsv.v = number / 100.; break;
        default: break;
        }
        return hsv;
    }

    void ColorPickerSlider::replaced(Property const& key, Object const& old, Object const& next)
    {
        Slider::replaced(key, old, next);
        if (&key == &ColorChannelDescriptor) refresh_tip();
        if (&key != &ValueDescriptor || Value() != unbox_value<double>(next)) return;
        refresh_tip();
        if (ColorChannel() == Channel::Alpha ||
            !Automation::Peers::AutomationPeer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged)) return;
        auto peerObject = Automation::Peers::FrameworkElementAutomationPeer::FromElement(self())
            .try_as<Automation::Peers::ColorPickerSliderAutomationPeer>();
        if (auto picker = GetParentColorPicker(); peerObject && picker)
        {
            auto hsv = current(picker);
            double previous = unbox_value<double>(old);
            auto before = ColorFromRgba(HsvToRgb(with_value(hsv, ColorChannel(), previous)));
            auto after = ColorFromRgba(HsvToRgb(with_value(hsv, ColorChannel(), Value())));
            get_self<SliderPeer>(peerObject)->RaiseValueChanged(before, after, previous, Value());
        }
    }

    void ColorPickerSlider::refresh_tip()
    {
        if (auto tooltip = tip.get())
        {
            tooltip.Content(box_value(GetToolTipString()));
            tooltip.IsEnabled(false);
            tooltip.IsEnabled(true);
        }
    }

    hstring ColorPickerSlider::GetToolTipString()
    {
        auto number = to_hstring(static_cast<int>(std::round(Value())));
        if (ColorChannel() == Channel::Alpha)
            return colorpicker::format(colorpicker::resource(L"ToolTipStringAlphaSlider"), { number });

        auto picker = GetParentColorPicker();
        std::wstring_view key;
        switch (ColorChannel())
        {
        case Channel::Hue: key = picker ? L"ToolTipStringHueSliderWithColorName" : L"ToolTipStringHueSliderWithoutColorName"; break;
        case Channel::Saturation: key = picker ? L"ToolTipStringSaturationSliderWithColorName" : L"ToolTipStringSaturationSliderWithoutColorName"; break;
        case Channel::Value: key = picker ? L"ToolTipStringValueSliderWithColorName" : L"ToolTipStringValueSliderWithoutColorName"; break;
        default: throw hresult_invalid_argument();
        }
        if (!picker) return colorpicker::format(colorpicker::resource(key), { number });
        auto color = ColorFromRgba(HsvToRgb(with_value(current(picker), ColorChannel(), Value())));
        return colorpicker::format(colorpicker::resource(key), { number, Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(color) });
    }

    Controls::ColorPickerHsvChannel ColorPickerSlider::DefaultColorChannel() { return Controls::ColorPickerHsvChannel::Value; }
}
