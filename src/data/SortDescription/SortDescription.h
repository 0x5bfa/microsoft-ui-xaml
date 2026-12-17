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
        SortDescription(hstring const& name, Data::CollectionViewSortDirection direction);

        void seal();
        void PropertyName(hstring const& name);
        void Direction(Data::CollectionViewSortDirection const& value);

    private:
        bool m_sealed{};

        void writable() const;

        void replacing(Property const& key, Object const&, Object const& value) override;
    };
}
