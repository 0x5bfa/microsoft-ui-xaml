// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Markup.XamlBindingHelper.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    struct XamlBindingHelper : generated::XamlBindingHelperT<XamlBindingHelper>
    {
        using Object = mux::runtime::Object;
        using Property = Xaml::DependencyProperty;
        using Base = generated::XamlBindingHelperT<XamlBindingHelper>;

        static Markup::IDataTemplateComponent GetDataTemplateComponent(Xaml::DependencyObject const& element)
        {
            if (!element) throw hresult_invalid_argument();
            return Base::GetDataTemplateComponent(element);
        }

        static void SetDataTemplateComponent(Xaml::DependencyObject const& element, Markup::IDataTemplateComponent const& value)
        {
            if (!element) throw hresult_invalid_argument();
            Base::SetDataTemplateComponent(element, value);
        }

        static void SuspendRendering(Xaml::UIElement const& target);
        static void ResumeRendering(Xaml::UIElement const& target);
        static Object ConvertValue(mux::runtime::TypeName const& type, Object const& value);

        static void SetPropertyFromString(Object const&, Property const&, hstring const&);
        static void SetPropertyFromBoolean(Object const&, Property const&, bool);
        static void SetPropertyFromChar16(Object const&, Property const&, char16_t);
        static void SetPropertyFromDateTime(Object const&, Property const&, winrt::Windows::Foundation::DateTime const&);
        static void SetPropertyFromDouble(Object const&, Property const&, double);
        static void SetPropertyFromInt32(Object const&, Property const&, int32_t);
        static void SetPropertyFromUInt32(Object const&, Property const&, uint32_t);
        static void SetPropertyFromInt64(Object const&, Property const&, int64_t);
        static void SetPropertyFromUInt64(Object const&, Property const&, uint64_t);
        static void SetPropertyFromSingle(Object const&, Property const&, float);
        static void SetPropertyFromPoint(Object const&, Property const&, winrt::Windows::Foundation::Point const&);
        static void SetPropertyFromRect(Object const&, Property const&, winrt::Windows::Foundation::Rect const&);
        static void SetPropertyFromSize(Object const&, Property const&, winrt::Windows::Foundation::Size const&);
        static void SetPropertyFromTimeSpan(Object const&, Property const&, winrt::Windows::Foundation::TimeSpan const&);
        static void SetPropertyFromByte(Object const&, Property const&, uint8_t);
        static void SetPropertyFromUri(Object const&, Property const&, winrt::Windows::Foundation::Uri const&);
        static void SetPropertyFromObject(Object const&, Property const&, Object const&);
        static void SetPropertyFromThickness(Object const&, Property const&, Xaml::Thickness const&);
        static void SetPropertyFromCornerRadius(Object const&, Property const&, Xaml::CornerRadius const&);
        static void SetPropertyFromColor(Object const&, Property const&, winrt::Windows::UI::Color const&);
    };
}
