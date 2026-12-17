// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_CONVERSION)
    XamlBindingHelper::Object XamlBindingHelper::ConvertValue(mux::runtime::TypeName const& type, Object const& value)
    {
        try
        {
            if (auto result = mux::runtime::markup::convert(type.Name, value)) return result;
        }
        catch (hresult_error const& error)
        {
            if (error.code() == E_OUTOFMEMORY) throw;
        }
        throw hresult_invalid_argument(L"Cannot convert value to type " + type.Name + L".");
    }
#else
#include "XamlBindingHelper.h"
#include "Rendering.h"

namespace winrt::Microsoft::UI::Xaml::Markup::implementation
{
    namespace Foundation = winrt::Windows::Foundation;

    void XamlBindingHelper::SuspendRendering(Xaml::UIElement const& target)
    {
        mux::runtime::markup::suspend_rendering(target, true);
    }

    void XamlBindingHelper::ResumeRendering(Xaml::UIElement const& target)
    {
        mux::runtime::markup::suspend_rendering(target, false);
    }

    namespace
    {
        // All compiled binding writes pass through the same local value store
        // as SetValue, including attached properties and change callbacks.
        template<typename T>
        void set(mux::runtime::Object const& target, Xaml::DependencyProperty const& dp, T const& value)
        {
            if (!target || !dp) throw hresult_invalid_argument();
            if constexpr (std::is_base_of_v<mux::runtime::Object, T>)
                if (!value) throw hresult_invalid_argument();
            target.as<Xaml::DependencyObject>().SetValue(dp, mux::runtime::box(value));
        }
    }

    void XamlBindingHelper::SetPropertyFromString(Object const& target, Property const& dp, hstring const& value)
    {
        // This overload writes string storage only. XAML literal conversion belongs to ConvertValue.
        if (mux::runtime::descriptor(dp).validate != &mux::runtime::validate_value<hstring>)
            throw hresult_invalid_argument();
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromBoolean(Object const& target, Property const& dp, bool value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromChar16(Object const& target, Property const& dp, char16_t value)
    {
        if (mux::runtime::descriptor(dp).validate == &mux::runtime::validate_value<char16_t>) set(target, dp, value);
        else set(target, dp, static_cast<int32_t>(value));
    }

    void XamlBindingHelper::SetPropertyFromDateTime(Object const& target, Property const& dp, Foundation::DateTime const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromDouble(Object const& target, Property const& dp, double value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromInt32(Object const& target, Property const& dp, int32_t value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromUInt32(Object const& target, Property const& dp, uint32_t value)
    {
        if (mux::runtime::descriptor(dp).validate == &mux::runtime::validate_value<uint32_t>) set(target, dp, value);
        else set(target, dp, static_cast<int32_t>(value));
    }

    void XamlBindingHelper::SetPropertyFromInt64(Object const& target, Property const& dp, int64_t value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromUInt64(Object const& target, Property const& dp, uint64_t value)
    {
        if (mux::runtime::descriptor(dp).validate == &mux::runtime::validate_value<uint64_t>) set(target, dp, value);
        else set(target, dp, static_cast<int64_t>(value));
    }

    void XamlBindingHelper::SetPropertyFromSingle(Object const& target, Property const& dp, float value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromPoint(Object const& target, Property const& dp, Foundation::Point const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromRect(Object const& target, Property const& dp, Foundation::Rect const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromSize(Object const& target, Property const& dp, Foundation::Size const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromTimeSpan(Object const& target, Property const& dp, Foundation::TimeSpan const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromByte(Object const& target, Property const& dp, uint8_t value)
    {
        // The original ABI boxed BYTE through the BOOLEAN overload for object storage.
        auto validate = mux::runtime::descriptor(dp).validate;
        if (validate == &mux::runtime::validate_value<uint8_t>) set(target, dp, value);
        else set(target, dp, value != 0);
    }

    void XamlBindingHelper::SetPropertyFromUri(Object const& target, Property const& dp, Foundation::Uri const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromObject(Object const& target, Property const& dp, Object const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromThickness(Object const& target, Property const& dp, Xaml::Thickness const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromCornerRadius(Object const& target, Property const& dp, Xaml::CornerRadius const& value)
    {
        set(target, dp, value);
    }

    void XamlBindingHelper::SetPropertyFromColor(Object const& target, Property const& dp, winrt::Windows::UI::Color const& value)
    {
        set(target, dp, value);
    }

    Markup::IDataTemplateComponent XamlBindingHelper::GetDataTemplateComponent(Xaml::DependencyObject const& element)
    {
        if (!element) throw hresult_invalid_argument();
        return Base::GetDataTemplateComponent(element);
    }

    void XamlBindingHelper::SetDataTemplateComponent(Xaml::DependencyObject const& element, Markup::IDataTemplateComponent const& value)
    {
        if (!element) throw hresult_invalid_argument();
        Base::SetDataTemplateComponent(element, value);
    }
}
#endif
