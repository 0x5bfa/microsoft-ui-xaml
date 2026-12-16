// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Data/BindingBase/BindingBase.h"

#include "Data.Binding.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct Binding : BindingT<Binding, BindingBase>
    {
        Xaml::PropertyPath Path() { return m_Path.get(); }
        void Path(Xaml::PropertyPath const& value) { check_mutable(); m_Path.set(value); }
        mux::runtime::tracker_ref<Xaml::PropertyPath> m_Path{ tracking };
        Data::BindingMode Mode() { return m_Mode; }
        void Mode(Data::BindingMode const& value) { check_mutable(); m_Mode = value; }
        Data::BindingMode m_Mode{ Data::BindingMode::OneWay };
        hstring themeSource;
        IInspectable Source() { return m_Source.get(); }
        void Source(IInspectable const& value) { check_mutable(); m_Source.set(value); hasSource = true; }
        mux::runtime::tracker_ref<IInspectable> m_Source{ tracking };
        Data::RelativeSource RelativeSource() { return m_RelativeSource.get(); }
        void RelativeSource(Data::RelativeSource const& value) { check_mutable(); m_RelativeSource.set(value); }
        mux::runtime::tracker_ref<Data::RelativeSource> m_RelativeSource{ tracking };
        hstring ElementName() { return m_ElementName; }
        void ElementName(hstring const& value) { check_mutable(); m_ElementName = value; }
        hstring m_ElementName{};
        Data::IValueConverter Converter() { return m_Converter.get(); }
        void Converter(Data::IValueConverter const& value) { check_mutable(); m_Converter.set(value); }
        mux::runtime::tracker_ref<Data::IValueConverter> m_Converter{ tracking };
        IInspectable ConverterParameter() { return m_ConverterParameter.get(); }
        void ConverterParameter(IInspectable const& value) { check_mutable(); m_ConverterParameter.set(value); }
        mux::runtime::tracker_ref<IInspectable> m_ConverterParameter{ tracking };
        hstring ConverterLanguage() { return m_ConverterLanguage; }
        void ConverterLanguage(hstring const& value) { check_mutable(); m_ConverterLanguage = value; }
        hstring m_ConverterLanguage{};
        IInspectable FallbackValue() { return m_FallbackValue.get(); }
        void FallbackValue(IInspectable const& value) { check_mutable(); m_FallbackValue.set(value); hasFallbackValue = true; }
        mux::runtime::tracker_ref<IInspectable> m_FallbackValue{ tracking };
        IInspectable TargetNullValue() { return m_TargetNullValue.get(); }
        void TargetNullValue(IInspectable const& value) { check_mutable(); m_TargetNullValue.set(value); hasTargetNullValue = true; }
        mux::runtime::tracker_ref<IInspectable> m_TargetNullValue{ tracking };
        Data::UpdateSourceTrigger UpdateSourceTrigger() { return m_UpdateSourceTrigger; }
        void UpdateSourceTrigger(Data::UpdateSourceTrigger const& value) { check_mutable(); m_UpdateSourceTrigger = value; }
        Data::UpdateSourceTrigger m_UpdateSourceTrigger{};
        bool hasSource{}, hasFallbackValue{}, hasTargetNullValue{};
        void freeze() noexcept { frozen = true; }

    private:
        void check_mutable() const
        {
            if (frozen) throw hresult_error(E_FAIL, L"A binding cannot be changed after it has been used.");
        }
        bool frozen{};
    };
}
