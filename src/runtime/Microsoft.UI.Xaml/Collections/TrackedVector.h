// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

namespace mux::runtime
{
    // Structural edits are validated as a unit before publishing a new list.
    // Keep the old children alive until parent links have been updated.
    template<class D, class T, class Base>
    struct TrackedVector : Tracked<D, Base>
    {
        using List = std::vector<T>;
        using Hook = std::function<void(List const&, List const&)>;
        Hook validate, changed;

        List snapshot()
        {
            this->tracking.check_thread();
            List result;
            for (auto& item : items) result.push_back(item->get());
            return result;
        }
        auto GetView() { return winrt::single_threaded_vector<T>(snapshot()).GetView(); }
        auto First() { return GetView().First(); }
        uint32_t Size() { this->tracking.check_thread(); return uint32_t(items.size()); }
        T GetAt(uint32_t i)
        {
            if (i >= Size()) throw winrt::hresult_out_of_bounds();
            return items[i]->get();
        }
        bool IndexOf(T const& value, uint32_t& index) { return GetView().IndexOf(value, index); }
        uint32_t GetMany(uint32_t i, winrt::array_view<T> out) { return GetView().GetMany(i, out); }
        void SetAt(uint32_t i, T const& value)
        {
            if (i >= Size()) throw winrt::hresult_out_of_bounds();
            auto next = snapshot();
            next[i] = value;
            replace(next);
        }
        void InsertAt(uint32_t i, T const& value)
        {
            if (i > Size()) throw winrt::hresult_out_of_bounds();
            auto next = snapshot();
            next.insert(next.begin() + i, value);
            replace(next);
        }
        void RemoveAt(uint32_t i)
        {
            if (i >= Size()) throw winrt::hresult_out_of_bounds();
            auto next = snapshot();
            next.erase(next.begin() + i);
            replace(next);
        }
        void Move(uint32_t from, uint32_t to)
        {
            if (from >= Size() || to >= Size()) throw winrt::hresult_out_of_bounds();
            auto next = snapshot();
            auto item = next[from];
            next.erase(next.begin() + from);
            next.insert(next.begin() + to, item);
            replace(next);
        }
        void Append(T const& value) { InsertAt(Size(), value); }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void Clear() { replace({}); }
        void ReplaceAll(winrt::array_view<T const> values) { replace(List(values.begin(), values.end())); }

    private:
        void replace(List const& next)
        {
            auto old = snapshot();
            if (validate) validate(old, next);
            decltype(items) pending;
            for (auto const& value : next)
            {
                if (!value) throw winrt::hresult_invalid_argument();
                auto item = std::make_unique<tracker_ref<T>>(this->tracking);
                item->set(value);
                pending.push_back(std::move(item));
            }
            items.swap(pending);
            if (changed) changed(old, next);
        }
        std::vector<std::unique_ptr<tracker_ref<T>>> items;
    };

    template<class T>
    struct ObjectVector : TrackedVector<ObjectVector<T>, T, winrt::implements<ObjectVector<T>,
        winrt::Windows::Foundation::Collections::IVector<T>,
        winrt::Windows::Foundation::Collections::IIterable<T>,
        ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>> {};

    // A read-only collection DP owns one list per instance. Materializing the
    // empty list must not create a local value or notify application code.
    template<class T>
    auto attached_list(xaml::DependencyObject const& owner, Property const& key)
    {
        using List = winrt::Windows::Foundation::Collections::IVector<T>;
        auto dp = property(key);
        if (auto value = owner.GetValue(dp)) return value.as<List>();
        auto result = winrt::make<ObjectVector<T>>();
        using Base = xaml::implementation::DependencyObject;
        winrt::get_self<Base>(owner)->initialize(key, result);
        return result;
    }
}
