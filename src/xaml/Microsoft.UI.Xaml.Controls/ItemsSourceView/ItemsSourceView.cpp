// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsSourceView/ItemsSourceView.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;
    using Bindable = Interop::IBindableVector;
    using BindableView = Interop::IBindableVectorView;
    using Iterator = winrt::Windows::Foundation::Collections::IIterator<Object>;

    struct BindableCursor : winrt::implements<BindableCursor, Interop::IBindableIterator>
    {
        explicit BindableCursor(Iterator const& value) : inner(value) {}
        Object Current() { return inner.Current(); }
        bool HasCurrent() { return inner.HasCurrent(); }
        bool MoveNext() { return inner.MoveNext(); }
        Iterator inner;
    };

    struct ChangeList : TrackedVector<ChangeList, Object, winrt::implements<ChangeList, Bindable, BindableView,
        Interop::IBindableIterable, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        BindableView GetView()
        {
            auto copy = make_self<ChangeList>();
            copy->ReplaceAll(snapshot());
            return copy.as<BindableView>();
        }
        Interop::IBindableIterator First()
        {
            return make<BindableCursor>(single_threaded_vector<Object>(snapshot()).First());
        }
    };

    ItemsSourceView::ItemsSourceView(IInspectable const& value)
    {
        if (!value) throw hresult_invalid_argument();
        source.set(value);
        auto items = make<ObjectVector<Object>>();
        items.ReplaceAll(item_snapshot(value));
        values.set(items);
        if (auto observable = value.try_as<Interop::INotifyCollectionChanged>())
            collectionToken = observable.CollectionChanged([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->update(nullptr, args);
            });
        else if (auto vector = value.try_as<Observable>())
            vectorToken = vector.VectorChanged([weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->update(args, nullptr);
            });
        else if (auto bindable = value.try_as<Interop::IBindableObservableVector>())
            bindableToken = bindable.VectorChanged([weak = get_weak()](auto const&, IInspectable const& args)
            {
                if (auto owner = weak.get()) owner->update(args.try_as<Change>(), nullptr);
            });
    }

    ItemsSourceView::~ItemsSourceView()
    {
        try
        {
            if (collectionToken) source.get().as<Interop::INotifyCollectionChanged>().CollectionChanged(collectionToken);
            if (vectorToken) source.get().as<Observable>().VectorChanged(vectorToken);
            if (bindableToken) source.get().as<Interop::IBindableObservableVector>().VectorChanged(bindableToken);
        }
        catch (...) { /* The source may already be disconnected during shutdown. */ }
    }

    int32_t ItemsSourceView::IndexOf(IInspectable const& item)
    {
        auto items = values.get();
        for (uint32_t i = 0; i < items.Size(); ++i)
            if (same_item(item, items.GetAt(i))) return int32_t(i);
        return -1;
    }

    void ItemsSourceView::update(Change const& change, Interop::NotifyCollectionChangedEventArgs const& original)
    {
        using Action = Interop::NotifyCollectionChangedAction;
        using Kind = winrt::Windows::Foundation::Collections::CollectionChange;
        auto items = values.get();
        auto data = source.get();
        auto args = original;
        auto kind = change ? change.CollectionChange() : Kind::Reset;
        if (auto vector = data.try_as<Data>(); vector && kind != Kind::Reset)
        {
            auto index = change.Index();
            Bindable added{ nullptr }, removed{ nullptr };
            if (kind != Kind::ItemInserted)
            {
                removed = make<ChangeList>();
                removed.Append(items.GetAt(index));
            }
            if (kind != Kind::ItemRemoved)
            {
                added = make<ChangeList>();
                added.Append(vector.GetAt(index));
            }
            if (kind == Kind::ItemChanged) items.SetAt(index, added.GetAt(0));
            else if (kind == Kind::ItemInserted) items.InsertAt(index, added.GetAt(0));
            else items.RemoveAt(index);
            auto action = kind == Kind::ItemChanged ? Action::Replace : kind == Kind::ItemInserted ? Action::Add : Action::Remove;
            args = Interop::NotifyCollectionChangedEventArgs(action, added, removed, added ? int32_t(index) : -1,
                removed ? int32_t(index) : -1);
        }
        else
        {
            items.ReplaceAll(item_snapshot(data));
            if (!args) args = Interop::NotifyCollectionChangedEventArgs(Action::Reset, nullptr, nullptr, -1, -1);
        }
        changed.notify(get_strong().as<Controls::ItemsSourceView>(), args);
    }

    int32_t ItemsSourceView::Count() { return int32_t(values.get().Size()); }

    winrt::Windows::Foundation::IInspectable ItemsSourceView::GetAt(int32_t index) { return values.get().GetAt(index); }

    bool ItemsSourceView::HasKeyIndexMapping() { return !!source.get().try_as<Controls::IKeyIndexMapping>(); }

    hstring ItemsSourceView::KeyFromIndex(int32_t index) { return source.get().as<Controls::IKeyIndexMapping>().KeyFromIndex(index); }

    int32_t ItemsSourceView::IndexFromKey(hstring const& key) { return source.get().as<Controls::IKeyIndexMapping>().IndexFromKey(key); }

    event_token ItemsSourceView::CollectionChanged(Handler const& handler) { return changed.add(handler); }

    void ItemsSourceView::CollectionChanged(event_token const& token) noexcept { changed.remove(token); }
}
