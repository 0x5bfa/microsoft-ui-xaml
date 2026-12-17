// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Data/BindingBase/BindingBase.h"

#include "Data.Binding.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct Binding : BindingT<Binding, BindingBase>
    {
        Xaml::PropertyPath Path();
        void Path(Xaml::PropertyPath const& value);
        mux::runtime::tracker_ref<Xaml::PropertyPath> m_Path{ tracking };
        Data::BindingMode Mode();
        void Mode(Data::BindingMode const& value);
        Data::BindingMode m_Mode{ Data::BindingMode::OneWay };
        hstring themeSource;
        IInspectable Source();
        void Source(IInspectable const& value);
        mux::runtime::tracker_ref<IInspectable> m_Source{ tracking };
        Data::RelativeSource RelativeSource();
        void RelativeSource(Data::RelativeSource const& value);
        mux::runtime::tracker_ref<Data::RelativeSource> m_RelativeSource{ tracking };
        hstring ElementName();
        void ElementName(hstring const& value);
        hstring m_ElementName{};
        Data::IValueConverter Converter();
        void Converter(Data::IValueConverter const& value);
        mux::runtime::tracker_ref<Data::IValueConverter> m_Converter{ tracking };
        IInspectable ConverterParameter();
        void ConverterParameter(IInspectable const& value);
        mux::runtime::tracker_ref<IInspectable> m_ConverterParameter{ tracking };
        hstring ConverterLanguage();
        void ConverterLanguage(hstring const& value);
        hstring m_ConverterLanguage{};
        IInspectable FallbackValue();
        void FallbackValue(IInspectable const& value);
        mux::runtime::tracker_ref<IInspectable> m_FallbackValue{ tracking };
        IInspectable TargetNullValue();
        void TargetNullValue(IInspectable const& value);
        mux::runtime::tracker_ref<IInspectable> m_TargetNullValue{ tracking };
        Data::UpdateSourceTrigger UpdateSourceTrigger();
        void UpdateSourceTrigger(Data::UpdateSourceTrigger const& value);
        Data::UpdateSourceTrigger m_UpdateSourceTrigger{};
        bool hasSource{}, hasFallbackValue{}, hasTargetNullValue{};
        void freeze() noexcept;

    private:
        void check_mutable() const;
        bool frozen{};
    };
}
