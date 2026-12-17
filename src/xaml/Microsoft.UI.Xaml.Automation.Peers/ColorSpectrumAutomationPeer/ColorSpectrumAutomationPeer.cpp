// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ColorSpectrumAutomationPeer/ColorSpectrumAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ColorSpectrum/ColorSpectrum.h"
#include <winrt/Microsoft.UI.Xaml.Markup.h>

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using SpectrumImpl = Controls::Primitives::implementation::ColorSpectrum;
    using colorpicker::resource;

    ColorSpectrumAutomationPeer::Object ColorSpectrumAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(pattern);
    }

    hstring ColorSpectrumAutomationPeer::GetLocalizedControlTypeCore()
    {
        return resource(L"LocalizedControlTypeColorSpectrum");
    }

    hstring ColorSpectrumAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        return name.empty() ? resource(L"AutomationNameColorSpectrum") : name;
    }

    hstring ColorSpectrumAutomationPeer::GetHelpTextCore()
    {
        return resource(L"HelpTextColorSpectrum");
    }

    ColorSpectrumAutomationPeer::Rect ColorSpectrumAutomationPeer::GetBoundingRectangleCore()
    {
        if (auto control = Owner().try_as<Spectrum>())
            return get_self<SpectrumImpl>(control)->GetBoundingRectangle();
        return {};
    }

    ColorSpectrumAutomationPeer::Point ColorSpectrumAutomationPeer::GetClickablePointCore()
    {
        auto rect = GetBoundingRectangle();
        return { rect.X + rect.Width / 2, rect.Y + rect.Height / 2 };
    }

    static hstring value_string(ColorSpectrumAutomationPeer::Color color, ColorSpectrumAutomationPeer::Hsva hsv)
    {
        return colorpicker::format(resource(L"ValueStringColorSpectrumWithColorName"), {
            Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(color), to_hstring(static_cast<int>(std::lround(hsv.x))),
            to_hstring(static_cast<int>(std::lround(hsv.y * 100))), to_hstring(static_cast<int>(std::lround(hsv.z * 100))) });
    }

    hstring ColorSpectrumAutomationPeer::Value()
    {
        auto control = Owner().as<Spectrum>();
        return value_string(control.Color(), control.HsvColor());
    }

    void ColorSpectrumAutomationPeer::SetValue(hstring const& value)
    {
        auto control = Owner().as<Spectrum>();
        auto color = unbox_value<Color>(Markup::XamlBindingHelper::ConvertValue(
            { hstring(name_of<Color>()), winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata }, box_value(value)));
        control.Color(color);
        // Ordinary Color assignments from ColorPicker suppress this event.
        get_self<SpectrumImpl>(control)->RaiseColorChanged();
    }

    void ColorSpectrumAutomationPeer::RaiseValueChanged(Color before, Color after, Hsva oldHsv, Hsva newHsv)
    {
        if (ListenerExists(AutomationEvents::PropertyChanged))
            RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::ValueProperty(),
                box_value(value_string(before, oldHsv)), box_value(value_string(after, newHsv)));
    }

    ColorSpectrumAutomationPeer::ColorSpectrumAutomationPeer(Spectrum const& value) { owner = value; }

    ColorSpectrumAutomationPeer::Type ColorSpectrumAutomationPeer::GetAutomationControlTypeCore() { return Type::Slider; }

    hstring ColorSpectrumAutomationPeer::GetClassNameCore() { return hstring(name_of<Spectrum>()); }

    bool ColorSpectrumAutomationPeer::IsReadOnly() { return false; }
}
