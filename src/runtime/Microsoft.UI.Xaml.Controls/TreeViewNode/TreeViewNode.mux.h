// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewNode.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace tree_collections = winrt::Windows::Foundation::Collections;

    // Both the hierarchy and the two writable projections of the selection
    // support IObservableVector even though the public IDL returns IVector.
    template<class T>
    using TreeVectorBase = winrt::implements<T, tree_collections::IVector<Controls::TreeViewNode>,
        tree_collections::IIterable<Controls::TreeViewNode>, tree_collections::IObservableVector<Controls::TreeViewNode>,
        ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>;

    struct TreeNodeVector : mux::runtime::TrackedVector<TreeNodeVector, Controls::TreeViewNode, TreeVectorBase<TreeNodeVector>>
    {
        using Base = mux::runtime::TrackedVector<TreeNodeVector, Controls::TreeViewNode, TreeVectorBase<TreeNodeVector>>;
        using Node = Controls::TreeViewNode;
        using Observable = tree_collections::IObservableVector<Node>;
        using Handler = tree_collections::VectorChangedEventHandler<Node>;
        using Change = tree_collections::CollectionChange;

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token token) noexcept { events.remove(token); }
        void Append(Node const& value) { InsertAt(Size(), value); }
        void InsertAt(uint32_t index, Node const& value)
        {
            Base::InsertAt(index, value);
            notify(Change::ItemInserted, index);
        }
        void SetAt(uint32_t index, Node const& value)
        {
            Base::SetAt(index, value);
            notify(Change::ItemChanged, index);
        }
        void RemoveAt(uint32_t index)
        {
            Base::RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void Clear()
        {
            if (!Size()) return;
            Base::Clear();
            notify(Change::Reset, 0);
        }
        void ReplaceAll(array_view<Node const> values)
        {
            // Filling a previously empty node in Expanding must not collapse
            // and re-expand it (which would re-enter the application).
            if (!Size() && values.size())
            {
                if (validate) validate({}, List(values.begin(), values.end()));
                for (auto const& value : values) Append(value);
                return;
            }
            Base::ReplaceAll(values);
            notify(Change::Reset, 0);
        }
        void synchronize(List const& values)
        {
            if (snapshot() == values) return;
            Base::ReplaceAll(values);
            events.notify(get_strong().as<Observable>(), make<mux::runtime::VectorChangeArgs>(Change::Reset, 0));
        }
        std::function<void(Change, uint32_t)> edited;
    private:
        void notify(Change change, uint32_t index)
        {
            if (edited) edited(change, index);
            events.notify(get_strong().as<Observable>(), make<mux::runtime::VectorChangeArgs>(change, index));
        }
        mux::runtime::CollectionEvent<Handler> events{ tracking };
    };

    struct TreeViewNode : winrt::implements<TreeViewNode, generated::TreeViewNodeT<TreeViewNode>,
        Data::ICustomPropertyProvider, winrt::Windows::Foundation::IStringable>
    {
        using Node = Controls::TreeViewNode;
        using Vector = tree_collections::IVector<Node>;
        using Change = tree_collections::CollectionChange;
        using List = TreeNodeVector::List;
        enum class Update { Structure, Reset, Expansion, Content, Glyph };
        enum class Selection { None, Partial, Full };

        weak_ref<TreeViewNode> get_weak() { return public_weak<TreeViewNode>(); }
        hstring GetRuntimeClassName() const override { return L"Microsoft.UI.Xaml.Controls.TreeViewNode"; }
        static int32_t DefaultDepth() { return -1; }
        Vector Children();
        Node Parent() { return parent.get(); }
        bool HasUnrealizedChildren() const { return unrealized; }
        void HasUnrealizedChildren(bool);
        void replaced(Property const&, Object const&, Object const&) override;
        void items_source(Object const&);
        Selection selection{};
        std::function<void(Node const&, Update)> onChange;

        mux::runtime::TypeName Type();
        Data::ICustomProperty GetCustomProperty(hstring const&) { return nullptr; }
        Data::ICustomProperty GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }
        hstring GetStringRepresentation() { return ToString(); }
        hstring ToString();
    private:
        void changed_tree(Update);
        void set_depth(int32_t);
        void update_children(List const&, List const&);
        void edit(Change, uint32_t);
        void synchronize();
        void update_has_children();
        weak_ref<Node> parent;
        mux::runtime::tracker_ref<Vector> children{ tracking };
        mux::runtime::tracker_ref<Object> source{ tracking };
        mux::runtime::tracker_ref<Controls::ItemsSourceView> view{ tracking };
        event_token sourceToken{};
        bool unrealized{}, writing{};
    };
}
