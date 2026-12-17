// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_CALENDARDATEPICKER)
    hstring CalendarDatePickerAutomationPeer::GetLocalizedControlTypeCore()
    {
        return mux::runtime::command_string(5522, L"calendar date picker");
    }

    AutomationPeer::Object CalendarDatePickerAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
        if (kind == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    void CalendarDatePickerAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::CalendarDatePicker>().IsCalendarOpen(true);
    }

    hstring CalendarDatePickerAutomationPeer::Value()
    {
        auto picker = Owner().as<Controls::CalendarDatePicker>();
        return get_self<Controls::implementation::CalendarDatePicker>(picker)->formatted();
    }

    void CalendarDatePickerAutomationPeer::SetValue(hstring const&)
    {
        // Preserve the read-only CalendarDatePicker provider's HRESULT. Date changes
        // go through the calendar's selection provider, never through a text setter.
        throw hresult_error(E_NOTIMPL, L"CalendarDatePicker exposes a read-only automation value.");
    }
#else
#include "Automation.Peers.CalendarDatePickerAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    CalendarDatePickerAutomationPeer::CalendarDatePickerAutomationPeer(Controls::CalendarDatePicker const& value) { owner = value; }

    CalendarDatePickerAutomationPeer::Type CalendarDatePickerAutomationPeer::GetAutomationControlTypeCore() { return Type::Button; }

    hstring CalendarDatePickerAutomationPeer::GetClassNameCore() { return L"CalendarDatePicker"; }

    bool CalendarDatePickerAutomationPeer::IsReadOnly() { return true; }
}
#endif
