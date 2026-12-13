// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Collections/CollectionEvent.h"
#if __has_include("Data.SortDescription.g.h")
#include "runtime/SortDescription/SortDescription.mux.h"
#endif

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    namespace wf = winrt::Windows::Foundation;
    namespace wc = wf::Collections;
    using Value = mux::runtime::Object;
    using Change = wc::CollectionChange;
    template<class T> using Ref = mux::runtime::tracker_ref<T>;
    template<class T> using List = wc::IObservableVector<T>;
    template<class D, class... I> using Tracked = mux::runtime::Tracked<D, implements<D, I...,
        ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;

    // Complete a publication even when an application handler fails. Report the
    // first error only after the output and currency agree again.
    struct Failure
    {
        std::exception_ptr error;
        template<class F> void attempt(F&& f)
        {
            try { f(); }
            catch (...) { if (!error) error = std::current_exception(); }
        }
        void check() const { if (error) std::rethrow_exception(error); }
    };

    template<class T> using Slot = std::unique_ptr<Ref<T>>;
    template<class T> Slot<T> hold(mux::runtime::Lifetime& owner, T const& value)
    {
        auto ref = std::make_unique<Ref<T>>(owner);
        ref->set(value);
        return ref;
    }

    template<class T> std::vector<T> snapshot(List<T> const& list)
    {
        std::vector<T> result;
        if (list)
        {
            auto count = list.Size();
            result.reserve(count);
            for (uint32_t i = 0; i < count; ++i) result.push_back(list.GetAt(i));
        }
        return result;
    }

    // Descriptor edits notify their owner before application handlers. The
    // same storage publishes read-only group lists with stable tracked slots.
    template<class T>
    struct ViewList : Tracked<ViewList<T>, List<T>, wc::IVector<T>, wc::IIterable<T>>
    {
        using Handler = wc::VectorChangedEventHandler<T>;
        using Storage = std::conditional_t<std::is_same_v<T, hstring>, hstring, Slot<T>>;
        explicit ViewList(std::function<void()> owner = {}) : changed(std::move(owner)) {}

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token token) noexcept { events.remove(token); }
        uint32_t Size() const { this->tracking.check_thread(); return uint32_t(items.size()); }
        T GetAt(uint32_t i) const
        {
            if (i >= Size()) throw hresult_out_of_bounds();
            if constexpr (std::is_same_v<T, hstring>) return items[i];
            else return items[i]->get();
        }
        bool IndexOf(T const& item, uint32_t& index) const
        {
            for (index = 0; index < Size(); ++index) if (GetAt(index) == item) return true;
            index = 0;
            return false;
        }
        uint32_t GetMany(uint32_t start, array_view<T> output) const
        {
            uint32_t n{};
            while (start < Size() && n < output.size()) output[n++] = GetAt(start++);
            return n;
        }
        auto GetView() const
        {
            std::vector<T> result;
            result.reserve(Size());
            for (uint32_t i = 0; i < Size(); ++i) result.push_back(GetAt(i));
            return single_threaded_vector<T>(std::move(result)).GetView();
        }
        auto First() const { return GetView().First(); }
        void ReplaceAll(array_view<T const> values) { writable(); assign(values); notify(Change::Reset, 0); }
        void Clear() { ReplaceAll({}); }
        void SetAt(uint32_t i, T const& value) { writable(); edit(Change::ItemChanged, i, value); }
        void InsertAt(uint32_t i, T const& value) { writable(); edit(Change::ItemInserted, i, value); }
        void RemoveAt(uint32_t i) { writable(); edit(Change::ItemRemoved, i); }
        void Append(T const& value) { InsertAt(Size(), value); }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }

        void load(T const& item) { items.push_back(store(item)); }
        void assign(array_view<T const> values)
        {
            decltype(items) next;
            next.reserve(values.size());
            for (auto const& value : values) next.push_back(store(value));
            items.swap(next);
        }
        void edit(Change action, uint32_t i)
        {
            if (i >= Size() || action != Change::ItemRemoved) throw hresult_out_of_bounds();
            items.erase(items.begin() + i);
            notify(action, i);
        }
        void edit(Change action, uint32_t i, T const& value)
        {
            if (i > Size() || (i == Size() && action != Change::ItemInserted)) throw hresult_out_of_bounds();
            if (action == Change::ItemInserted) items.insert(items.begin() + i, store(value));
            else items[i] = store(value);
            notify(action, i);
        }
        void notify(Change action, uint32_t index)
        {
            Failure failure;
            if (changed) failure.attempt(changed);
            failure.attempt([&] {
                events.notify(this->get_strong().template as<List<T>>(), make<mux::runtime::VectorChangeArgs>(action, index));
            });
            failure.check();
        }

    private:
        std::function<void()> changed;
        std::vector<Storage> items;
        mux::runtime::CollectionEvent<Handler> events{ this->tracking };

        void writable() const
        {
            this->tracking.check_thread();
            if (!changed) throw hresult_illegal_method_call(L"The view owns the group list.");
        }
        Storage store(T const& value)
        {
            if constexpr (std::is_same_v<T, hstring>) return value;
            else
            {
                if constexpr (!std::is_same_v<T, Value>) if (!value) throw hresult_invalid_argument();
#if __has_include("Data.SortDescription.g.h")
                if constexpr (std::is_same_v<T, Data::SortDescription>)
                    get_self<implementation::SortDescription>(value)->seal();
#endif
                return hold(this->tracking, value);
            }
        }
    };

    template<class T, class F> List<T> ensure(Ref<List<T>>& slot, F&& changed)
    {
        auto value = slot.get();
        if (!value)
        {
            value = make<ViewList<T>>(std::forward<F>(changed));
            slot.set(value);
        }
        return value;
    }
}
