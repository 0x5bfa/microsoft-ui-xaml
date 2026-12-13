// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.SortDescription.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct SortDescription : generated::SortDescriptionT<SortDescription>
    {
        using Base = generated::SortDescriptionT<SortDescription>;
        using Base::Direction;
        using Base::PropertyName;

        SortDescription() = default;
        SortDescription(hstring const& name, Data::CollectionViewSortDirection direction)
        {
            PropertyName(name);
            Direction(direction);
        }

        void seal() { m_sealed = true; }
        void PropertyName(hstring const& name) { writable(); Base::PropertyName(name); }
        void Direction(Data::CollectionViewSortDirection const& value) { writable(); Base::Direction(value); }

    private:
        bool m_sealed{};

        void writable() const
        {
            if (m_sealed) throw hresult_illegal_method_call(L"A SortDescription in a collection is sealed.");
        }

        void replacing(Property const& key, Object const&, Object const& value) override
        {
            writable();
            if (&key == &DirectionDescriptor)
            {
                auto direction = unbox_value<Data::CollectionViewSortDirection>(value);
                if (direction != Data::CollectionViewSortDirection::Ascending &&
                    direction != Data::CollectionViewSortDirection::Descending) throw hresult_invalid_argument();
            }
        }
    };
}
