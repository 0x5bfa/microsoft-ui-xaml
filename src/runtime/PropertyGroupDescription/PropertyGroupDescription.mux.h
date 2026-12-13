// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.PropertyGroupDescription.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct PropertyGroupDescription : generated::PropertyGroupDescriptionT<PropertyGroupDescription>
    {
        using Comparison = Data::CollectionViewStringComparison;
        static constexpr Comparison DefaultStringComparison() { return Comparison::Ordinal; }

        PropertyGroupDescription() = default;
        explicit PropertyGroupDescription(hstring const& name, Data::IValueConverter const& converter = nullptr,
            Comparison comparison = Comparison::Ordinal)
        {
            PropertyName(name);
            Converter(converter);
            StringComparison(comparison);
        }

        Object GroupNameFromItemCore(Object const& item, int32_t level, hstring const& culture) override
        {
            auto value = BindingExpression::evaluate(item, PropertyName());
            if (auto converter = Converter())
                return converter.Convert(value, { L"Object", winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive },
                    box_value(level), culture);
            return value;
        }

        bool NamesMatchCore(Object const& a, Object const& b) override
        {
            auto comparison = StringComparison();
            if (comparison == Comparison::Ordinal || !a || !b) return GroupDescription::NamesMatchCore(a, b);
            auto left = a.try_as<hstring>();
            auto right = b.try_as<hstring>();
            if (!left || !right) return GroupDescription::NamesMatchCore(a, b);
            if (comparison == Comparison::OrdinalIgnoreCase)
                return CompareStringOrdinal(left->c_str(), int(left->size()), right->c_str(), int(right->size()), TRUE) == CSTR_EQUAL;
            auto invariant = comparison == Comparison::InvariantCulture || comparison == Comparison::InvariantCultureIgnoreCase;
            auto ignoreCase = comparison == Comparison::CurrentCultureIgnoreCase || comparison == Comparison::InvariantCultureIgnoreCase;
            return CompareStringEx(invariant ? LOCALE_NAME_INVARIANT : LOCALE_NAME_USER_DEFAULT,
                ignoreCase ? NORM_IGNORECASE : 0, left->c_str(), int(left->size()), right->c_str(), int(right->size()),
                nullptr, nullptr, 0) == CSTR_EQUAL;
        }

    private:
        void replacing(Property const& key, Object const&, Object const& value) override
        {
            if (&key != &StringComparisonDescriptor) return;
            auto comparison = unbox_value<Comparison>(value);
            if (comparison < Comparison::CurrentCulture || comparison > Comparison::OrdinalIgnoreCase)
                throw hresult_invalid_argument();
        }
        void changed(Property const& key) override
        {
            if (&key == &PropertyNameDescriptor || &key == &StringComparisonDescriptor || &key == &ConverterDescriptor)
                OnPropertyChanged(make<implementation::PropertyChangedEventArgs>(hstring(key.name)));
        }
    };
}
