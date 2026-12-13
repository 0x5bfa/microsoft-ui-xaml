// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/CurrentChangingEventArgs/CurrentChangingEventArgs.mux.h"
#include "runtime/PropertyChangedEventArgs/PropertyChangedEventArgs.mux.h"
#include "CollectionView.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    Observer::~Observer()
    {
        if (!token) return;
        try
        {
            auto owner = source.get();
            if (!owner) return;
            switch (kind)
            {
            case Kind::Vector: owner.as<Items>().VectorChanged(token); break;
            case Kind::Collection: owner.as<Interop::INotifyCollectionChanged>().CollectionChanged(token); break;
            case Kind::Bindable: owner.as<Interop::IBindableObservableVector>().VectorChanged(token); break;
            }
        }
        catch (hresult_error const&) { /* The source apartment has closed. */ }
    }

    void Observer::observe(Value const& value, std::function<void(Change, uint32_t)> const& callback)
    {
        source.set(value);
        if (!value) return;
        auto handler = [callback](auto const&, Value const& arg)
        {
            auto event = arg.try_as<wc::IVectorChangedEventArgs>();
            if (event) callback(event.CollectionChange(), event.Index());
            else callback(Change::Reset, 0);
        };
        if (auto vector = value.try_as<Items>()) token = vector.VectorChanged(handler);
        else if (auto collection = value.try_as<Interop::INotifyCollectionChanged>())
        {
            kind = Kind::Collection;
            token = collection.CollectionChanged([callback](auto const&, Interop::NotifyCollectionChangedEventArgs const& e)
            {
                using Action = Interop::NotifyCollectionChangedAction;
                auto one = [](auto const& list) { return list && list.Size() == 1; };
                if (e && e.Action() == Action::Add && e.NewStartingIndex() >= 0 && one(e.NewItems()))
                    callback(Change::ItemInserted, uint32_t(e.NewStartingIndex()));
                else if (e && e.Action() == Action::Remove && e.OldStartingIndex() >= 0 && one(e.OldItems()))
                    callback(Change::ItemRemoved, uint32_t(e.OldStartingIndex()));
                else if (e && e.Action() == Action::Replace && e.NewStartingIndex() >= 0 &&
                    e.NewStartingIndex() == e.OldStartingIndex() && one(e.OldItems()) && one(e.NewItems()))
                    callback(Change::ItemChanged, uint32_t(e.NewStartingIndex()));
                else callback(Change::Reset, 0);
            });
        }
        else if (auto bindable = value.try_as<Interop::IBindableObservableVector>())
        {
            kind = Kind::Bindable;
            token = bindable.VectorChanged(handler);
        }
    }

    GroupNode::GroupNode(Value const& value, bool isComputed, bool bottom) : computed(isComputed)
    {
        key.set(value);
        if (!bottom) children.set(make<ViewList<Value>>());
    }

    Items GroupNode::GroupItems()
    {
        if (wrapper) return key.get().as<Items>();
        if (!computed)
            if (auto items = observer.source.get().try_as<Items>()) return items;
        if (auto list = children.get()) return list;
        return get_strong().as<Items>();
    }

    void GroupNode::count_changed()
    {
        property.notify(get_strong().as<Value>(), make<implementation::PropertyChangedEventArgs>(L"ItemCount"));
    }

    mux::runtime::TypeName GroupNode::Type() const
    {
        using Kind = winrt::Windows::UI::Xaml::Interop::TypeKind;
        if (computed) return { L"Object", Kind::Primitive };
        return { L"Microsoft.UI.Xaml.Data.ICollectionViewGroup", Kind::Metadata };
    }

    Data::ICustomProperty GroupNode::GetCustomProperty(hstring const& name)
    {
        if (name == L"Group") return make<Member>(name, [](Value const& v) { return v.as<Node>().Group(); });
        if (name == L"GroupItems" || name == L"Items")
            return make<Member>(name, [](Value const& v) -> Value { return v.as<Node>().GroupItems(); });
        if (computed && (name == L"Key" || name == L"Name"))
            return make<Member>(name, [](Value const& v) { return get_self<GroupNode>(v.as<Node>())->key.get(); });
#if __has_include("Data.SortDescription.g.h")
        if (name == L"ItemCount")
            return make<Member>(name, [](Value const& v) { return box_value(v.as<Data::ICollectionViewGroup2>().ItemCount()); }, L"Int32");
        if (name == L"IsBottomLevel")
            return make<Member>(name, [](Value const& v) { return box_value(v.as<Data::ICollectionViewGroup2>().IsBottomLevel()); }, L"Boolean");
#endif
        return nullptr;
    }

    mux::runtime::TypeName View::Type() const
    {
        return { L"Microsoft.UI.Xaml.Data.ICollectionView", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
    }

    Data::ICustomProperty View::GetCustomProperty(hstring const& name)
    {
        using CV = Data::ICollectionView;
        if (name == L"CurrentItem") return make<Member>(name, [](Value const& v) { return v.as<CV>().CurrentItem(); });
        if (name == L"CollectionGroups") return make<Member>(name, [](Value const& v) -> Value { return v.as<CV>().CollectionGroups(); });
        if (name == L"CurrentPosition") return make<Member>(name, [](Value const& v) { return box_value(v.as<CV>().CurrentPosition()); }, L"Int32");
        if (name == L"IsCurrentAfterLast") return make<Member>(name, [](Value const& v) { return box_value(v.as<CV>().IsCurrentAfterLast()); }, L"Boolean");
        if (name == L"IsCurrentBeforeFirst") return make<Member>(name, [](Value const& v) { return box_value(v.as<CV>().IsCurrentBeforeFirst()); }, L"Boolean");
        if (name == L"HasMoreItems") return make<Member>(name, [](Value const& v) { return box_value(v.as<CV>().HasMoreItems()); }, L"Boolean");
        return nullptr;
    }

    void View::initialize(Value const& value, bool preGrouped, hstring const& path)
    {
        itemsPath = path;
        grouped = preGrouped;
        direct = !grouped && (value.try_as<Vector>() || value.try_as<Interop::IBindableVector>() ||
            value.try_as<VectorView>() || value.try_as<Interop::IBindableVectorView>());
        observer.observe(value, [weak = get_weak()](Change action, uint32_t index)
        {
            if (auto self = weak.get()) self->source_changed(action, index);
        });
        if (grouped)
        {
            groups.set(make<ViewList<Value>>());
            refresh_groups();
        }
        else if (!direct) reset_items(mux::runtime::item_snapshot(value));
    }

    uint32_t View::Size()
    {
        tracking.check_thread();
        if (!direct) return uint32_t(output.size());
        auto source = observer.source.get();
        if (auto v = source.try_as<Vector>()) return v.Size();
        if (auto v = source.try_as<Interop::IBindableVector>()) return v.Size();
        if (auto v = source.try_as<VectorView>()) return v.Size();
        return source.as<Interop::IBindableVectorView>().Size();
    }

    Value View::GetAt(uint32_t index)
    {
        if (index >= Size()) throw hresult_out_of_bounds();
        if (!direct) return output[index]->get();
        auto source = observer.source.get();
        if (auto v = source.try_as<Vector>()) return v.GetAt(index);
        if (auto v = source.try_as<Interop::IBindableVector>()) return v.GetAt(index);
        if (auto v = source.try_as<VectorView>()) return v.GetAt(index);
        return source.as<Interop::IBindableVectorView>().GetAt(index);
    }

    VectorView View::GetView()
    {
        if (direct)
        {
            auto source = observer.source.get();
            if (auto v = source.try_as<Vector>()) return v.GetView();
            if (auto v = source.try_as<VectorView>()) return v;
        }
        Values items(Size());
        GetMany(0, items);
        return single_threaded_vector<Value>(std::move(items)).GetView();
    }

    bool View::IndexOf(Value const& value, uint32_t& index)
    {
        if (direct)
        {
            auto source = observer.source.get();
            if (auto vector = source.try_as<Vector>()) return vector.IndexOf(value, index);
            if (auto vector = source.try_as<Interop::IBindableVector>()) return vector.IndexOf(value, index);
            if (auto vector = source.try_as<VectorView>()) return vector.IndexOf(value, index);
            return source.as<Interop::IBindableVectorView>().IndexOf(value, index);
        }
        for (index = 0; index < Size(); ++index)
            if (mux::runtime::same_item(GetAt(index), value)) return true;
        index = 0;
        return false;
    }

    uint32_t View::GetMany(uint32_t start, array_view<Value> values)
    {
        uint32_t count{};
        while (start < Size() && count < values.size()) values[count++] = GetAt(start++);
        return count;
    }

    void View::ReplaceAll(array_view<Value const> values)
    {
        write([&](auto const& v)
        {
            if constexpr (requires { v.ReplaceAll(values); }) v.ReplaceAll(values);
            else
            {
                v.Clear();
                for (auto const& item : values) v.Append(item);
            }
        });
    }

    bool View::HasMoreItems()
    {
        auto loader = observer.source.get().try_as<Data::ISupportIncrementalLoading>();
        return loader && loader.HasMoreItems();
    }

    wf::IAsyncOperation<Data::LoadMoreItemsResult> View::LoadMoreItemsAsync(uint32_t count)
    {
        auto loader = observer.source.get().try_as<Data::ISupportIncrementalLoading>();
        if (!loader) throw hresult_error(E_NOTIMPL, L"The source does not support incremental loading.");
        return loader.LoadMoreItemsAsync(count);
    }

    void View::property(hstring const& name)
    {
        properties.notify(get_strong().as<Value>(), make<implementation::PropertyChangedEventArgs>(name));
    }

    void View::notify(Change action, uint32_t index)
    {
        vectorChanged.notify(get_strong().as<Items>(), make<mux::runtime::VectorChangeArgs>(action, index));
    }

    bool View::begin_move(bool canCancel)
    {
        auto args = make<implementation::CurrentChangingEventArgs>(canCancel);
        changing.notify(get_strong().as<Value>(), args);
        return !args.Cancel();
    }

    bool View::place(int32_t index)
    {
        auto size = int32_t(Size());
        position = std::clamp(index, -1, size);
        before = position < 0;
        after = position >= size;
        current.set(before || after ? nullptr : GetAt(uint32_t(position)));
        return !before && !after;
    }

    void View::publish(Currency const& old, bool raiseChanged)
    {
        Failure failure;
        if (old.index != position) failure.attempt([&] { property(L"CurrentPosition"); });
        if (old.item != current.get()) failure.attempt([&] { property(L"CurrentItem"); });
        if (old.after != after) failure.attempt([&] { property(L"IsCurrentAfterLast"); });
        if (old.before != before) failure.attempt([&] { property(L"IsCurrentBeforeFirst"); });
        if (raiseChanged) failure.attempt([&] { changed.notify(get_strong().as<Value>(), nullptr); });
        failure.check();
    }

    bool View::MoveCurrentTo(Value const& value)
    {
        if (!begin_move(true)) return false;
        auto old = currency();
        uint32_t index{};
        bool valid = place(IndexOf(value, index) ? int32_t(index) : -1);
        publish(old, true);
        return valid;
    }

    bool View::MoveCurrentToPosition(int32_t index)
    {
        if (!begin_move(true)) return false;
        auto old = currency();
        bool valid = place(index);
        publish(old, true);
        return valid;
    }

    void View::adjust(Change action, uint32_t index, bool shaped)
    {
        Failure failure;
        failure.attempt([&] { notify(action, index); });
        auto old = currency();
        bool move{};
        int32_t next = position;
        if (shaped && action == Change::ItemInserted && Size() == 1) next = -1;
        else if (action == Change::ItemInserted && int32_t(index) <= position) ++next;
        else if (action == Change::ItemRemoved && int32_t(index) < position) --next;
        else if (position >= 0 && (action == Change::Reset ||
            (int32_t(index) == position && action != Change::ItemInserted)))
        {
            move = true;
            failure.attempt([&] { begin_move(false); });
            if (action == Change::ItemRemoved || (action == Change::ItemChanged && shaped))
                next = std::min(position, int32_t(Size()) - 1);
            else
            {
                uint32_t found{};
                next = old.item && IndexOf(old.item, found) ? int32_t(found) : 0;
            }
        }
        if (move || next != position)
        {
            place(next);
            failure.attempt([&] { publish(old, move); });
        }
        failure.check();
    }

    void View::reset_items(Values const& values)
    {
        decltype(output) next;
        next.reserve(values.size());
        for (auto const& item : values) next.push_back(hold(tracking, item));
        output.swap(next);
    }

    void View::edit_items(Change action, uint32_t index, Value const& item)
    {
        if (index > output.size() || (index == output.size() && action != Change::ItemInserted))
            throw hresult_out_of_bounds();
        if (action == Change::ItemInserted) output.insert(output.begin() + index, hold(tracking, item));
        else if (action == Change::ItemRemoved) output.erase(output.begin() + index);
        else output[index]->set(item);
    }

    Node View::create_group(Value const& value)
    {
        auto group = make_self<GroupNode>(value, false, true);
        auto items = BindingExpression::evaluate(value, itemsPath);
        group->assign(mux::runtime::item_snapshot(items));
        group->observer.observe(items, [weak = get_weak(), member = group->public_weak<GroupNode>()](Change action, uint32_t index)
        {
            if (auto node = member.get())
            {
                auto source = node->observer.source.get();
                auto values = mux::runtime::item_snapshot(source);
                Failure failure;
                if (action == Change::Reset || index > values.size() ||
                    (action != Change::ItemRemoved && index == values.size()))
                {
                    node->assign(values);
                    action = Change::Reset;
                    failure.attempt([&] { node->notify(action, 0); });
                }
                else if (action == Change::ItemRemoved) failure.attempt([&] { node->edit(action, index); });
                else failure.attempt([&] { node->edit(action, index, values[index]); });
                if (auto self = weak.get()) self->change_group(node.as<Node>(), action, index);
                failure.check();
            }
        });
        return group.as<Node>();
    }

    void View::refresh_groups()
    {
        Values all, entries;
        for (auto const& value : mux::runtime::item_snapshot(observer.source.get()))
        {
            auto node = create_group(value);
            entries.push_back(node);
            for (auto const& leaf : node.GroupItems()) all.push_back(leaf);
        }
        reset_items(all);
        auto list = groups.get();
        auto data = get_self<ViewList<Value>>(list);
        data->assign(entries);
        data->notify(Change::Reset, 0);
    }

    void View::change_group(Node const& node, Change action, uint32_t index)
    {
        auto list = groups.get();
        uint32_t offset{};
        for (auto const& item : list)
        {
            auto group = item.as<Node>();
            if (node == group)
            {
                if (action == Change::Reset)
                {
                    Values all;
                    for (auto const& entry : list)
                        for (auto const& value : entry.as<Node>().GroupItems()) all.push_back(value);
                    reset_items(all);
                    adjust(action, 0, false);
                }
                else
                {
                    edit_items(action, offset + index, action == Change::ItemRemoved ? nullptr : node.GroupItems().GetAt(index));
                    adjust(action, offset + index, false);
                }
                return;
            }
            offset += group.GroupItems().Size();
        }
    }

    void View::source_changed(Change action, uint32_t index)
    {
        if (!grouped)
        {
            if (!direct) reset_items(mux::runtime::item_snapshot(observer.source.get()));
            adjust(action, index, false);
            return;
        }
        if (action == Change::Reset)
        {
            refresh_groups();
            adjust(action, 0, false);
            return;
        }
        auto list = groups.get();
        auto data = get_self<ViewList<Value>>(list);
        uint32_t offset{};
        for (uint32_t i = 0; i < index; ++i) offset += list.GetAt(i).as<Node>().GroupItems().Size();
        Node next{ nullptr };
        if (action != Change::ItemRemoved)
        {
            auto source = mux::runtime::item_snapshot(observer.source.get());
            if (index >= source.size()) throw hresult_out_of_bounds();
            next = create_group(source[index]);
        }
        if (action != Change::ItemInserted)
        {
            auto count = list.GetAt(index).as<Node>().GroupItems().Size();
            while (count)
            {
                edit_items(Change::ItemRemoved, offset + --count);
                adjust(Change::ItemRemoved, offset + count, false);
            }
        }
        if (next)
        {
            data->edit(action, index, next);
            for (auto const& item : next.GroupItems())
            {
                edit_items(Change::ItemInserted, offset, item);
                adjust(Change::ItemInserted, offset++, false);
            }
        }
        else data->edit(action, index);
    }
}
