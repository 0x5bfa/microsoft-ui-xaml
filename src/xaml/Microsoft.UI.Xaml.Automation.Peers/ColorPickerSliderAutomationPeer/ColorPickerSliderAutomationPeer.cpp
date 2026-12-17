// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ColorPickerSliderAutomationPeer/ColorPickerSliderAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ColorPickerSlider/ColorPickerSlider.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Channel = Controls::ColorPickerHsvChannel;
    using SliderImpl = Controls::Primitives::implementation::ColorPickerSlider;

    ColorPickerSliderAutomationPeer::Object ColorPickerSliderAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        auto control = Owner().try_as<Slider>();
        if (control && control.ColorChannel() != Channel::Alpha && pattern == Pattern::Value)
            return get_strong().as<Automation::Provider::IValueProvider>();
        return SliderAutomationPeer::GetPatternCore(pattern);
    }

    hstring ColorPickerSliderAutomationPeer::describe(Color color, double number)
    {
        std::wstring_view key;
        switch (Owner().as<Slider>().ColorChannel())
        {
        case Channel::Hue: key = L"ValueStringHueSliderWithColorName"; break;
        case Channel::Saturation: key = L"ValueStringSaturationSliderWithColorName"; break;
        case Channel::Value: key = L"ValueStringValueSliderWithColorName"; break;
        default: return {};
        }
        return colorpicker::format(colorpicker::resource(key), { to_hstring(static_cast<int>(std::round(number))),
            Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(color) });
    }

    hstring ColorPickerSliderAutomationPeer::Value()
    {
        auto control = Owner().as<Slider>();
        if (auto picker = get_self<SliderImpl>(control)->GetParentColorPicker())
            return describe(picker.Color(), control.Value());
        return {};
    }

    void ColorPickerSliderAutomationPeer::SetValue(hstring const& value)
    {
        wchar_t* end{};
        auto number = std::wcstod(value.c_str(), &end);
        if (end == value.c_str() || *end || !std::isfinite(number)) throw hresult_invalid_argument();
        SliderAutomationPeer::SetValue(number);
    }

    void ColorPickerSliderAutomationPeer::RaiseValueChanged(Color before, Color after, double oldValue, double newValue)
    {
        if (ListenerExists(AutomationEvents::PropertyChanged))
            RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::ValueProperty(),
                box_value(describe(before, oldValue)), box_value(describe(after, newValue)));
    }

    ColorPickerSliderAutomationPeer::ColorPickerSliderAutomationPeer(Slider const& value) { owner = value; }

    bool ColorPickerSliderAutomationPeer::IsReadOnly() { return !IsEnabledCore(); }
}
