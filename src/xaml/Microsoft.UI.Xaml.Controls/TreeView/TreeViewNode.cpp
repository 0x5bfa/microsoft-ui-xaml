// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewNode.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewNode::Vector TreeViewNode::Children()
    {
        if (!children.get())
        {
            auto result = make_self<TreeNodeVector>();
            result->validate = [weak = get_weak()](List const&, List const& next)
            {
                if (auto owner = weak.get())
                {
                    std::set<void*> seen;
                    for (auto current = owner.as<Node>(); current; current = current.Parent())
                        seen.insert(winrt::get_abi(current));
                    for (auto const& child : next)
                    {
                        if (!child || !seen.insert(winrt::get_abi(child)).second)
                            throw hresult_invalid_argument(L"A tree cannot contain a cycle or duplicate children.");
                        if (auto previous = child.Parent(); previous && previous != owner.as<Node>())
                            throw hresult_invalid_argument(L"Remove the node from its previous parent first.");
                    }
                }
            };
            result->changed = [weak = get_weak()](List const& old, List const& next)
            {
                if (auto owner = weak.get()) owner->update_children(old, next);
            };
            result->edited = [weak = get_weak()](Change action, uint32_t index)
            {
                if (auto owner = weak.get()) owner->edit(action, index);
            };
            children.set(result.as<Vector>());
        }
        return children.get();
    }

    void TreeViewNode::changed_tree(Update kind)
    {
        auto node = get_strong().as<Node>();
        auto root = node;
        while (auto ancestor = root.Parent()) root = ancestor;
        if (auto callback = get_self<TreeViewNode>(root)->onChange) callback(node, kind);
    }

    void TreeViewNode::replaced(Property const& key, Object const& old, Object const& value)
    {
        Xaml::implementation::DependencyObject::replaced(key, old, value);
        if (&key == &IsExpandedDescriptor) changed_tree(Update::Expansion);
        else if (&key == &ContentDescriptor) changed_tree(Update::Content);
        else if (&key == &HasChildrenDescriptor) changed_tree(Update::Glyph);
    }

    void TreeViewNode::set_depth(int32_t value)
    {
        update(DepthDescriptor, Source::Inherited, box_value(value));
        if (auto list = children.get())
            for (auto const& child : list) get_self<TreeViewNode>(child)->set_depth(value + 1);
    }

    void TreeViewNode::update_children(List const& old, List const& next)
    {
        std::set<void*> remaining;
        for (auto const& child : next) remaining.insert(winrt::get_abi(child));
        for (auto const& child : old)
        {
            if (!remaining.contains(winrt::get_abi(child)))
            {
                auto impl = get_self<TreeViewNode>(child);
                impl->parent = nullptr;
                impl->set_depth(-1);
            }
        }
        auto self = get_strong().as<Node>();
        for (auto const& child : next)
        {
            if (child.Parent() != self)
            {
                auto impl = get_self<TreeViewNode>(child);
                impl->parent = self;
                impl->set_depth(Depth() + 1);
            }
        }
        update_has_children();
    }

    void TreeViewNode::update_has_children()
    {
        update(HasChildrenDescriptor, Source::Inherited,
            box_value(unrealized || (children.get() && children.get().Size() != 0)));
    }

    void TreeViewNode::HasUnrealizedChildren(bool value)
    {
        tracking.check_thread();
        unrealized = value;
        update_has_children();
    }

    void TreeViewNode::edit(Change action, uint32_t index)
    {
        auto list = Children();
        if (!writing && source.get())
        {
            // An observable source synchronously echoes writes to the node.
            // Keep the existing node (and its expansion and selection) alive.
            auto write = [&](auto const& target)
            {
                if (action == Change::ItemInserted) target.InsertAt(index, list.GetAt(index).Content());
                else if (action == Change::ItemRemoved) target.RemoveAt(index);
                else if (action == Change::ItemChanged) target.SetAt(index, list.GetAt(index).Content());
                else
                {
                    target.Clear();
                    for (auto const& item : list) target.Append(item.Content());
                }
            };
            writing = true;
            try
            {
                if (auto target = source.get().try_as<Interop::IBindableVector>()) write(target);
                else if (auto vector = source.get().try_as<tree_collections::IVector<Object>>()) write(vector);
            }
            catch (...)
            {
                writing = false;
                synchronize();
                throw;
            }
            writing = false;
        }
        changed_tree(action == Change::Reset ? Update::Reset : Update::Structure);
        if (!list.Size() && Parent()) IsExpanded(false);
    }

    void TreeViewNode::items_source(Object const& value)
    {
        if (value == source.get()) return;
        auto next = value ? Controls::ItemsSourceView(value) : nullptr;
        if (sourceToken) view.get().CollectionChanged(sourceToken);
        sourceToken = {};
        source.set(value);
        view.set(next);
        if (next)
        {
            sourceToken = next.CollectionChanged([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && !owner->writing) owner->synchronize();
            });
        }
        synchronize();
    }

    void TreeViewNode::synchronize()
    {
        auto current = view.get();
        auto vector = Children();
        auto impl = get_self<TreeNodeVector>(vector);
        auto old = impl->snapshot();
        List result;
        // Preserve node identities through moves and resets, including
        // repeated data items with distinct containers.
        std::map<void*, std::vector<Node>> pool;
        for (auto iter = old.rbegin(); iter != old.rend(); ++iter)
            pool[winrt::get_abi(iter->Content())].push_back(*iter);
        for (int32_t i = 0; current && i < current.Count(); ++i)
        {
            auto value = current.GetAt(i);
            auto& matches = pool[winrt::get_abi(value)];
            if (matches.empty())
            {
                Node node;
                node.Content(value);
                result.push_back(node);
            }
            else
            {
                result.push_back(matches.back());
                matches.pop_back();
            }
        }
        if (old == result) return;
        impl->synchronize(result);
        changed_tree(result.empty() ? Update::Reset : Update::Structure);
    }

    mux::runtime::TypeName TreeViewNode::Type()
    {
        return { winrt::get_class_name(get_strong().as<Object>()), winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
    }

    hstring TreeViewNode::ToString()
    {
        auto content = Content();
        if (content && content != get_strong().as<Object>()) return mux::runtime::item_text(content);
        return Type().Name;
    }

    weak_ref<TreeViewNode> TreeViewNode::get_weak() { return public_weak<TreeViewNode>(); }

    hstring TreeViewNode::GetRuntimeClassName() const { return L"Microsoft.UI.Xaml.Controls.TreeViewNode"; }

    int32_t TreeViewNode::DefaultDepth() { return -1; }

    TreeViewNode::Node TreeViewNode::Parent() { return parent.get(); }

    bool TreeViewNode::HasUnrealizedChildren() const { return unrealized; }

    Data::ICustomProperty TreeViewNode::GetCustomProperty(hstring const&) { return nullptr; }

    Data::ICustomProperty TreeViewNode::GetIndexedProperty(hstring const&, mux::runtime::TypeName const&) { return nullptr; }

    hstring TreeViewNode::GetStringRepresentation() { return ToString(); }
}
