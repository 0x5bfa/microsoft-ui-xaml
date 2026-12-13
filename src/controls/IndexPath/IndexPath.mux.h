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
        explicit IndexPath(int32_t index) : path{ index } {}
        IndexPath(int32_t group, int32_t item) : path{ group, item } {}
        explicit IndexPath(std::vector<int32_t> indices) : path(std::move(indices)) {}

        static Controls::IndexPath CreateFrom(int32_t index) { return make<IndexPath>(index); }
        static Controls::IndexPath CreateFrom(int32_t group, int32_t item) { return make<IndexPath>(group, item); }
        static Controls::IndexPath CreateFromIndices(Indices const& indices)
        {
            std::vector<int32_t> result;
            if (indices)
            {
                result.reserve(indices.Size());
                for (auto index : indices) result.push_back(index);
            }
            return make<IndexPath>(std::move(result));
        }

        int32_t GetSize() const { return static_cast<int32_t>(path.size()); }
        int32_t GetAt(int32_t index) const
        {
            if (index < 0 || index >= GetSize()) throw hresult_out_of_bounds();
            return path[index];
        }
        int32_t CompareTo(Controls::IndexPath const& other) const
        {
            if (!other) throw hresult_invalid_argument();
            auto count = other.GetSize();
            for (int32_t i = 0; i < std::min(GetSize(), count); ++i)
            {
                auto value = other.GetAt(i);
                if (path[i] != value) return path[i] < value ? -1 : 1;
            }
            return (GetSize() > count) - (GetSize() < count);
        }
        hstring ToString() const
        {
            std::wstring result = L"R";
            for (int32_t index : path) result += L"." + std::to_wstring(index);
            return hstring{ result };
        }
        Controls::IndexPath CloneWithChildIndex(int32_t index) const
        {
            auto child = path;
            child.push_back(index);
            return make<IndexPath>(std::move(child));
        }
    private:
        std::vector<int32_t> path;
    };
}
