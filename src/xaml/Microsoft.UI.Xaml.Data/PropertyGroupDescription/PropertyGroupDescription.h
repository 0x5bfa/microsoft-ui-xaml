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
            Comparison comparison = Comparison::Ordinal);

        Object GroupNameFromItemCore(Object const& item, int32_t level, hstring const& culture) override;

        bool NamesMatchCore(Object const& a, Object const& b) override;

    private:
        void replacing(Property const& key, Object const&, Object const& value) override;
        void changed(Property const& key) override;
    };
}
