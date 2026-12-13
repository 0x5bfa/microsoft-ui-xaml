// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ViewList.h"
#include "controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation::views
{
    using Values = std::vector<Value>;
    using Items = List<Value>;
    using Node = Data::ICollectionViewGroup;
    using Vector = wc::IVector<Value>;
    using VectorView = wc::IVectorView<Value>;
    using Changed = wc::VectorChangedEventHandler<Value>;

    struct Member : implements<Member, Data::ICustomProperty>
    {
        using Getter = Value (*)(Value const&);
        Member(hstring const& name, Getter getter, hstring const& type = L"Object") :
            name(name), getter(getter), type(type) {}
        mux::runtime::TypeName Type() const { return { type, winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive }; }
        hstring Name() const { return name; }
        bool CanRead() const { return true; }
        bool CanWrite() const { return false; }
        Value GetValue(Value const& owner) const { return getter(owner); }
        void SetValue(Value const&, Value const&) { throw hresult_illegal_method_call(); }
        Value GetIndexedValue(Value const&, Value const&) { throw hresult_illegal_method_call(); }
        void SetIndexedValue(Value const&, Value const&, Value const&) { throw hresult_illegal_method_call(); }

    private:
        hstring name;
        Getter getter;
        hstring type;
    };

    struct ChangeProjection;
    struct Observer
    {
        explicit Observer(mux::runtime::Lifetime& owner) : source(owner) {}
        ~Observer();
        void observe(Value const&, std::function<void(Change, uint32_t)> const&);
        bool projecting() const;
        uint32_t size() const;
        Value at(uint32_t index) const;
        Values items() const;
        Ref<Value> source;
        std::shared_ptr<ChangeProjection> projection;
        event_token token{};
        enum class Kind { Vector, Bindable, Collection } kind{};
    };

    // A group is a vector of all its leaves. GroupItems on the computed group
    // itself exposes its immediate children. The outer wrapper exposes leaves.
    struct GroupNode : implements<GroupNode, Node,
#if __has_include("Data.SortDescription.g.h")
        Data::ICollectionViewGroup2,
#endif
        Data::ICustomPropertyProvider, Data::INotifyPropertyChanged, ViewList<Value>>
    {
        GroupNode(Value const& key, bool computed, bool bottom);
        Value Group() { return computed ? get_strong().as<Value>() : key.get(); }
        Items GroupItems();
        int32_t ItemCount() { return int32_t(wrapper ? GroupItems().Size() : Size()); }
        std::vector<uint64_t> order;
        bool IsBottomLevel() const { return !children.get(); }
        mux::runtime::TypeName Type() const;
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }
        hstring GetStringRepresentation()
        {
            auto value = key.get();
            if (!computed && !value) return L"Microsoft.UI.Xaml.Data.CollectionViewGroup";
            return mux::runtime::item_text(value);
        }
        event_token PropertyChanged(Data::PropertyChangedEventHandler const& handler) { return property.add(handler); }
        void PropertyChanged(event_token token) noexcept { property.remove(token); }
        void count_changed();
        Ref<Value> key{ tracking };
        Ref<Items> children{ tracking };
        bool computed;
        bool wrapper{};
        Observer observer{ tracking };
        mux::runtime::CollectionEvent<Data::PropertyChangedEventHandler> property{ tracking };
    };

    struct View : Tracked<View, Data::ICollectionView, Items, Vector, wc::IIterable<Value>,
        Data::INotifyPropertyChanged, Data::ICustomPropertyProvider>
    {
        void initialize(Value const& value, bool preGrouped, hstring const& path);
        uint32_t Size();
        Value GetAt(uint32_t index);
        VectorView GetView();
        auto First() { return GetView().First(); }
        bool IndexOf(Value const& value, uint32_t& index);
        uint32_t GetMany(uint32_t start, array_view<Value> values);
        void Append(Value const& value) { write([&](auto const& vector) { vector.Append(value); }); }
        void InsertAt(uint32_t index, Value const& value) { write([&](auto const& vector) { vector.InsertAt(index, value); }); }
        void SetAt(uint32_t index, Value const& value) { write([&](auto const& vector) { vector.SetAt(index, value); }); }
        void RemoveAt(uint32_t index) { write([&](auto const& vector) { vector.RemoveAt(index); }); }
        void RemoveAtEnd() { write([](auto const& vector) { vector.RemoveAtEnd(); }); }
        void Clear() { write([](auto const& vector) { vector.Clear(); }); }
        void ReplaceAll(array_view<Value const> values);

        Value CurrentItem() { return current.get(); }
        int32_t CurrentPosition() const { tracking.check_thread(); return position; }
        bool IsCurrentBeforeFirst() const { tracking.check_thread(); return before; }
        bool IsCurrentAfterLast() const { tracking.check_thread(); return after; }
        bool MoveCurrentTo(Value const& value);
        bool MoveCurrentToPosition(int32_t index);
        bool MoveCurrentToFirst() { return MoveCurrentToPosition(0); }
        bool MoveCurrentToLast() { return MoveCurrentToPosition(int32_t(Size()) - 1); }
        bool MoveCurrentToNext() { return MoveCurrentToPosition(position + 1); }
        bool MoveCurrentToPrevious() { return MoveCurrentToPosition(position - 1); }
        Items CollectionGroups() { return grouped ? groups.get() : nullptr; }
        bool HasMoreItems();
        wf::IAsyncOperation<Data::LoadMoreItemsResult> LoadMoreItemsAsync(uint32_t count);

        using CurrentHandler = wf::EventHandler<Value>;
        event_token CurrentChanging(Data::CurrentChangingEventHandler const& h) { return changing.add(h); }
        void CurrentChanging(event_token token) noexcept { changing.remove(token); }
        event_token CurrentChanged(CurrentHandler const& h) { return changed.add(h); }
        void CurrentChanged(event_token token) noexcept { changed.remove(token); }
        event_token VectorChanged(Changed const& h) { return vectorChanged.add(h); }
        void VectorChanged(event_token token) noexcept { vectorChanged.remove(token); }
        event_token PropertyChanged(Data::PropertyChangedEventHandler const& h) { return properties.add(h); }
        void PropertyChanged(event_token token) noexcept { properties.remove(token); }
        mux::runtime::TypeName Type() const;
        Data::ICustomProperty GetCustomProperty(hstring const&);
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }
        hstring GetStringRepresentation() const { return L"Microsoft.UI.Xaml.Data.CollectionView"; }

    protected:
        virtual bool writable() const { return !grouped; }
        virtual void source_changed(Change, uint32_t);
        void property(hstring const& name);
        void notify(Change, uint32_t);
        bool begin_move(bool canCancel);
        struct Currency { Value item; int32_t index; bool before, after; };
        Currency currency() { return { current.get(), position, before, after }; }
        bool place(int32_t);
        void publish(Currency const&, bool raiseChanged);
        void adjust(Change, uint32_t, bool shaped);
        void reset_items(Values const&);
        void edit_items(Change, uint32_t, Value const& = nullptr);
        std::vector<Slot<Value>> output;
        Observer observer{ tracking };
        Ref<Items> groups{ tracking };
        bool grouped{}, direct{};
        Ref<Value> current{ tracking };
        int32_t position{ -1 };
        bool before{ true }, after{};

    private:
        template<class F> void write(F const& action)
        {
            if (!writable() || observer.projecting()) throw hresult_illegal_method_call();
            auto source = observer.source.get();
            if (auto vector = source.try_as<Vector>()) action(vector);
            else if (auto bindable = source.try_as<Interop::IBindableVector>()) action(bindable);
            else throw hresult_illegal_method_call();
        }
        hstring itemsPath;
        Node create_group(Value const&);
        void change_group(Node const&, Change, uint32_t);
        void refresh_groups();
        mux::runtime::CollectionEvent<Data::CurrentChangingEventHandler> changing{ tracking };
        mux::runtime::CollectionEvent<CurrentHandler> changed{ tracking };
        mux::runtime::CollectionEvent<Changed> vectorChanged{ tracking };
        mux::runtime::CollectionEvent<Data::PropertyChangedEventHandler> properties{ tracking };
    };
}
