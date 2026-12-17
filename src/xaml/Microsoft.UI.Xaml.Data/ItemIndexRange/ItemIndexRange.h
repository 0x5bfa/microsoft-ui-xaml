// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.ItemIndexRange.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct ItemIndexRange : ItemIndexRangeT<ItemIndexRange>
    {
        ItemIndexRange(int32_t firstIndex, uint32_t length) : first(firstIndex), count(length) {}
        int32_t FirstIndex() const noexcept { return first; }
        uint32_t Length() const noexcept { return count; }
        int32_t LastIndex() const noexcept { return int32_t(uint32_t(first) + count - 1); }
    private:
        int32_t const first;
        uint32_t const count;
    };
}
