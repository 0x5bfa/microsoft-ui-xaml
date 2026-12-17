// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.SortDescription.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    SortDescription::SortDescription(hstring const& name, Data::CollectionViewSortDirection direction)
    {
            PropertyName(name);
            Direction(direction);
        }

    void SortDescription::seal() { m_sealed = true; }

    void SortDescription::PropertyName(hstring const& name) { writable(); Base::PropertyName(name); }

    void SortDescription::Direction(Data::CollectionViewSortDirection const& value) { writable(); Base::Direction(value); }

    void SortDescription::writable() const
    {
            if (m_sealed) throw hresult_illegal_method_call(L"A SortDescription in a collection is sealed.");
        }

    void SortDescription::replacing(Property const& key, Object const&, Object const& value)
    {
            writable();
            if (&key == &DirectionDescriptor)
            {
                auto direction = unbox_value<Data::CollectionViewSortDirection>(value);
                if (direction != Data::CollectionViewSortDirection::Ascending &&
                    direction != Data::CollectionViewSortDirection::Descending) throw hresult_invalid_argument();
            }
        }
}
