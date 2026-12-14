// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/InkToolbarStrokeWidthSliderAutomationPeer/InkToolbarStrokeWidthSliderAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    InkToolbarStrokeWidthSliderAutomationPeer::InkToolbarStrokeWidthSliderAutomationPeer(Controls::Primitives::InkToolbarStrokeWidthSlider const& owner)
        : PeerBase(owner)
    {
        // Resolve here (peer creation, UI thread) and cache; the same lookup from the GetHelpTextCore UIA
        // callback can escape as a fail-fast.
        try { m_rangeFormat = ink::String(L"InkToolbarStrokeWidthSliderRangeFormat"); }
        catch (...) { m_rangeFormat = L"Minimum %1!s!, maximum %2!s!"; }
        try { m_nameFormat = ink::String(L"InkToolbarStrokeWidthSliderNameFormat"); }
        catch (...) { m_nameFormat = L"%1!s!, %2!s!"; }
    }

    winrt::Windows::Foundation::IInspectable InkToolbarStrokeWidthSliderAutomationPeer::GetPatternCore(Automation::Peers::PatternInterface const& patternInterface)
    {
        // Narrator reads a plain Slider's RangeValue as a percentage of (Maximum - Minimum). Exposing a
        // Value pattern makes it announce the absolute stroke width (e.g. "2") instead.
        if (patternInterface == Automation::Peers::PatternInterface::Value)
        {
            return make<WidthValue>(Owner().as<Controls::Primitives::RangeBase>()).as<Object>();
        }

        return __super::GetPatternCore(patternInterface);
    }

    winrt::hstring InkToolbarStrokeWidthSliderAutomationPeer::GetNameCore()
    {
        // Narrator reads the name on every focus but does not reliably speak HelpText or the RangeValue
        // bounds for a Value-pattern slider, so fold the absolute minimum and maximum stroke width into
        // the name to guarantee they are announced.
        auto baseName = __super::GetNameCore();
        if (auto owner = Owner().try_as<Controls::Primitives::RangeBase>())
        {
            auto range = ink::Format(
                m_rangeFormat, ValueToString(owner.Minimum()).c_str(), ValueToString(owner.Maximum()).c_str());
            if (!range.empty())
            {
                if (baseName.empty())
                {
                    return range;
                }
                return ink::Format(m_nameFormat, baseName.c_str(), range.c_str());
            }
        }

        return baseName;
    }


    winrt::hstring InkToolbarStrokeWidthSliderAutomationPeer::WidthValue::Value()
    {
        if (auto owner = m_slider.get())
        {
            return ValueToString(owner.Value());
        }

        return L"";
    }

    void InkToolbarStrokeWidthSliderAutomationPeer::WidthValue::SetValue(winrt::hstring const& value)
    {
        auto owner = m_slider.get();
        if (!owner)
        {
            return;
        }

        if (IsReadOnly()) throw hresult_error(HRESULT(0x80040200));
        double parsed = 0.0;
        try
        {
            auto text = winrt::to_string(value);
            size_t used{};
            parsed = std::stod(text, &used);
            if (!std::isfinite(parsed) || used != text.size()) throw hresult_invalid_argument();
        }
        catch (...)
        {
            // UIA SetValue contract: a value that is not a number is rejected.
            throw winrt::hresult_invalid_argument();
        }

        owner.Value(std::clamp(parsed, owner.Minimum(), owner.Maximum()));
    }

    void InkToolbarStrokeWidthSliderAutomationPeer::RaiseValueChanged(double oldValue, double newValue)
    {
        __super::RaisePropertyChangedEvent(
            Automation::ValuePatternIdentifiers::ValueProperty(),
            box_value(ValueToString(oldValue)),
            box_value(ValueToString(newValue)));
    }

    winrt::hstring InkToolbarStrokeWidthSliderAutomationPeer::ValueToString(double value)
    {
        // Report the actual stroke width, not a rounded integer, so fractional widths are announced
        // accurately. Whole widths read as "2" rather than "2.0".
        if (value == std::floor(value))
        {
            return winrt::to_hstring(static_cast<int>(value));
        }

        std::wstring text = std::to_wstring(value);
        text.erase(text.find_last_not_of(L'0') + 1);
        if (!text.empty() && text.back() == L'.')
        {
            text.pop_back();
        }
        return winrt::hstring{ text };
    }
}
