// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.IndexPath.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct IndexPath : IndexPathT<IndexPath>
    {
        using Indices = winrt::Windows::Foundation::Collections::IVector<int32_t>;
        IndexPath() = default;
        explicit IndexPath(int32_t index);
        IndexPath(int32_t group, int32_t item);
        explicit IndexPath(std::vector<int32_t> indices);

        static Controls::IndexPath CreateFrom(int32_t index);
        static Controls::IndexPath CreateFrom(int32_t group, int32_t item);
        static Controls::IndexPath CreateFromIndices(Indices const& indices);

        int32_t GetSize() const;
        int32_t GetAt(int32_t index) const;
        int32_t CompareTo(Controls::IndexPath const& other) const;
        hstring ToString() const;
        Controls::IndexPath CloneWithChildIndex(int32_t index) const;
    private:
        std::vector<int32_t> path;
    };
}
