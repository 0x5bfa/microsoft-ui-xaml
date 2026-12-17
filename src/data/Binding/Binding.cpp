// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.Binding.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    Xaml::PropertyPath Binding::Path() { return m_Path.get(); }

    void Binding::Path(Xaml::PropertyPath const& value) { check_mutable(); m_Path.set(value); }

    Data::BindingMode Binding::Mode() { return m_Mode; }

    void Binding::Mode(Data::BindingMode const& value) { check_mutable(); m_Mode = value; }

    winrt::Windows::Foundation::IInspectable Binding::Source() { return m_Source.get(); }

    void Binding::Source(IInspectable const& value) { check_mutable(); m_Source.set(value); hasSource = true; }

    Data::RelativeSource Binding::RelativeSource() { return m_RelativeSource.get(); }

    void Binding::RelativeSource(Data::RelativeSource const& value) { check_mutable(); m_RelativeSource.set(value); }

    hstring Binding::ElementName() { return m_ElementName; }

    void Binding::ElementName(hstring const& value) { check_mutable(); m_ElementName = value; }

    Data::IValueConverter Binding::Converter() { return m_Converter.get(); }

    void Binding::Converter(Data::IValueConverter const& value) { check_mutable(); m_Converter.set(value); }

    winrt::Windows::Foundation::IInspectable Binding::ConverterParameter() { return m_ConverterParameter.get(); }

    void Binding::ConverterParameter(IInspectable const& value) { check_mutable(); m_ConverterParameter.set(value); }

    hstring Binding::ConverterLanguage() { return m_ConverterLanguage; }

    void Binding::ConverterLanguage(hstring const& value) { check_mutable(); m_ConverterLanguage = value; }

    winrt::Windows::Foundation::IInspectable Binding::FallbackValue() { return m_FallbackValue.get(); }

    void Binding::FallbackValue(IInspectable const& value) { check_mutable(); m_FallbackValue.set(value); hasFallbackValue = true; }

    winrt::Windows::Foundation::IInspectable Binding::TargetNullValue() { return m_TargetNullValue.get(); }

    void Binding::TargetNullValue(IInspectable const& value) { check_mutable(); m_TargetNullValue.set(value); hasTargetNullValue = true; }

    Data::UpdateSourceTrigger Binding::UpdateSourceTrigger() { return m_UpdateSourceTrigger; }

    void Binding::UpdateSourceTrigger(Data::UpdateSourceTrigger const& value) { check_mutable(); m_UpdateSourceTrigger = value; }

    void Binding::freeze() noexcept { frozen = true; }

    void Binding::check_mutable() const
    {
            if (frozen) throw hresult_error(E_FAIL, L"A binding cannot be changed after it has been used.");
        }
}
