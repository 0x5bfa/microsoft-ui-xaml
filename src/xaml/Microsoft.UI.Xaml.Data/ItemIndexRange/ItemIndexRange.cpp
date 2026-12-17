// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.ItemIndexRange.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    ItemIndexRange::ItemIndexRange(int32_t firstIndex, uint32_t length) : first(firstIndex), count(length) {}

    int32_t ItemIndexRange::FirstIndex() const noexcept { return first; }

    uint32_t ItemIndexRange::Length() const noexcept { return count; }

    int32_t ItemIndexRange::LastIndex() const noexcept { return int32_t(uint32_t(first) + count - 1); }
}
