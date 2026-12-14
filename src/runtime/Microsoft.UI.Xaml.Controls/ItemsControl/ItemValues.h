// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Data/BindingExpression/BindingExpression.mux.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace mux::runtime
{
    inline Object item_value(Object const& item, std::wstring_view path)
    {
        return xaml::Data::implementation::BindingExpression::evaluate(item, path);
    }

    inline bool same_item(Object const& a, Object const& b)
    {
        if (a == b) return true;
        if (!a || !b) return false;
        using namespace winrt::Windows::Foundation;
        auto left = a.try_as<IPropertyValue>();
        auto right = b.try_as<IPropertyValue>();
        if (!left || !right || left.Type() != right.Type()) return false;
        switch (left.Type())
        {
        case PropertyType::String: return left.GetString() == right.GetString();
        case PropertyType::Boolean: return left.GetBoolean() == right.GetBoolean();
        case PropertyType::Guid: return left.GetGuid() == right.GetGuid();
        case PropertyType::DateTime: return left.GetDateTime() == right.GetDateTime();
        case PropertyType::TimeSpan: return left.GetTimeSpan() == right.GetTimeSpan();
        case PropertyType::Int64: return left.GetInt64() == right.GetInt64();
        case PropertyType::UInt64: return left.GetUInt64() == right.GetUInt64();
        default: return left.IsNumericScalar() && left.GetDouble() == right.GetDouble();
        }
    }

    inline winrt::hstring item_text(Object const& value)
    {
        if (!value) return {};
        if (auto text = value.try_as<winrt::hstring>()) return *text;
        if (auto provider = value.try_as<xaml::Data::ICustomPropertyProvider>()) return provider.GetStringRepresentation();
        if (auto text = value.try_as<winrt::Windows::Foundation::IStringable>()) return text.ToString();
        if (auto number = value.try_as<winrt::Windows::Foundation::IPropertyValue>())
        {
            using winrt::Windows::Foundation::PropertyType;
            if (number.Type() == PropertyType::Boolean) return number.GetBoolean() ? L"True" : L"False";
            if (number.Type() == PropertyType::UInt64) return winrt::to_hstring(number.GetUInt64());
            if (number.Type() == PropertyType::Single || number.Type() == PropertyType::Double)
                return winrt::to_hstring(number.GetDouble());
            if (number.IsNumericScalar()) return winrt::to_hstring(number.GetInt64());
        }
        return winrt::get_class_name(value);
    }

    inline std::vector<Object> item_snapshot(Object const& source)
    {
        std::vector<Object> items;
        if (!source) return items;
        if (auto iterable = source.try_as<winrt::Windows::Foundation::Collections::IIterable<Object>>())
        {
            for (auto const& item : iterable) items.push_back(item);
        }
        else if (auto bindable = source.try_as<xaml::Interop::IBindableIterable>())
        {
            auto cursor = bindable.First();
            while (cursor.HasCurrent())
            {
                items.push_back(cursor.Current());
                cursor.MoveNext();
            }
        }
        else throw winrt::hresult_invalid_argument(L"ItemsSource must be iterable.");
        return items;
    }
}
