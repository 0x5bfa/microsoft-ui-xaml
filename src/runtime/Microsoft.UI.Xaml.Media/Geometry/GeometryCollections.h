// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace mux::runtime::geometry
{
    // A list can belong to several independent paths. The observing shapes
    // own the callbacks and can detach by releasing them, even during a call.
    using Invalidate = std::function<void()>;
    struct Listeners
    {
        void watch(std::shared_ptr<Invalidate> const& callback)
        {
            std::erase_if(listeners, [](auto const& weak) { return weak.expired(); });
            listeners.push_back(callback);
        }

        void notify()
        {
            auto snapshot = listeners;
            for (auto const& weak : snapshot)
                if (auto callback = weak.lock()) (*callback)();
        }

    private:
        std::vector<std::weak_ptr<Invalidate>> listeners;
    };

    template<class D, class T, class Base>
    struct ObjectList : TrackedVector<D, T, Base>
    {
        ObjectList() { this->changed = [this](auto const&, auto const&) { listeners.notify(); }; }
        Listeners listeners;
    };

    // Value elements cannot use tracker_ref. Delegate indexing, bulk writes
    // and iterator versioning to the C++/WinRT value vector.
    template<class D, class T, class Base>
    struct ValueList : Tracked<D, Base>
    {
        Listeners listeners;
        auto GetView() { return vector().GetView(); }
        auto First() { return vector().First(); }
        uint32_t Size() { return vector().Size(); }
        T GetAt(uint32_t index) { return vector().GetAt(index); }
        bool IndexOf(T const& value, uint32_t& index) { return vector().IndexOf(value, index); }
        uint32_t GetMany(uint32_t index, winrt::array_view<T> items) { return vector().GetMany(index, items); }
        void SetAt(uint32_t index, T const& value) { vector().SetAt(index, value); listeners.notify(); }
        void InsertAt(uint32_t index, T const& value) { vector().InsertAt(index, value); listeners.notify(); }
        void RemoveAt(uint32_t index) { vector().RemoveAt(index); listeners.notify(); }
        void Append(T const& value) { vector().Append(value); listeners.notify(); }
        void RemoveAtEnd() { vector().RemoveAtEnd(); listeners.notify(); }
        void Clear() { vector().Clear(); listeners.notify(); }
        void ReplaceAll(winrt::array_view<T const> items) { vector().ReplaceAll(items); listeners.notify(); }

    private:
        winrt::Windows::Foundation::Collections::IVector<T> values{ winrt::single_threaded_vector<T>() };
        auto const& vector() { this->tracking.check_thread(); return values; }
    };
}
