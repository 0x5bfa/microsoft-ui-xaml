// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SelectionModel/SelectionModel.h"
#include "xaml/Microsoft.UI.Xaml.Controls/IndexPath/IndexPath.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SelectionModel/SelectionModelChildrenRequestedEventArgs.h"
#include "Controls.SelectionModelSelectionChangedEventArgs.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SelectionModel/SelectionTree.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using SelectionObject = winrt::Windows::Foundation::IInspectable;
    namespace selection_collections = winrt::Windows::Foundation::Collections;

    // Keep weak references to the selected groups. An outstanding view must not
    // keep either the source or a discarded selection tree alive.
    template<typename T>
    struct SelectionView : winrt::implements<SelectionView<T>, selection_collections::IVectorView<T>,
        selection_collections::IIterable<T>>
    {
        using View = selection_collections::IVectorView<T>;
        struct Group
        {
            std::weak_ptr<SelectionNode> node;
            Controls::IndexPath path;
        };

        explicit SelectionView(std::shared_ptr<SelectionNode> const& root)
        {
            if constexpr (std::is_same_v<T, SelectionObject>)
                if (!root->Source()) return;
            SelectionTreeHelper::Traverse(root, false, [this](auto const& info)
            {
                if (auto selected = info.Node->SelectedCount())
                {
                    groups.push_back({ info.Node, info.Path });
                    count += selected;
                }
            });
        }

        uint32_t Size() { return count; }
        T GetAt(uint32_t index)
        {
            if (index >= count) throw hresult_out_of_bounds();
            for (auto const& group : groups)
            {
                auto node = group.node.lock();
                if (!node) throw hresult_error(E_FAIL, L"Selection changed after the selection view was read.");
                auto n = static_cast<uint32_t>(node->SelectedCount());
                if (index < n)
                {
                    auto target = node->SelectedIndices().at(index);
                    if constexpr (std::is_same_v<T, SelectionObject>)
                    {
                        auto source = node->ItemsSourceView();
                        if (!source) throw hresult_error(E_FAIL);
                        return source.GetAt(target);
                    }
                    else return get_self<IndexPath>(group.path)->CloneWithChildIndex(target);
                }
                index -= n;
            }
            throw hresult_error(E_FAIL, L"Selection changed after the selection view was read.");
        }
        bool IndexOf(T const& value, uint32_t& index)
        {
            for (index = 0; index < count; ++index)
            {
                if constexpr (std::is_same_v<T, SelectionObject>)
                {
                    if (mux::runtime::same_item(GetAt(index), value)) return true;
                }
                else if (value && GetAt(index).CompareTo(value) == 0) return true;
            }
            index = 0;
            return false;
        }
        uint32_t GetMany(uint32_t start, array_view<T> values)
        {
            uint32_t copied{};
            while (start < count && copied < values.size()) values[copied++] = GetAt(start++);
            return copied;
        }
        struct Iterator : winrt::implements<Iterator, selection_collections::IIterator<T>>
        {
            explicit Iterator(View const& value) : view(value) {}
            bool HasCurrent() { return position < view.Size(); }
            T Current() { return view.GetAt(position); }
            bool MoveNext()
            {
                if (!HasCurrent()) throw hresult_out_of_bounds();
                ++position;
                return HasCurrent();
            }
            uint32_t GetMany(array_view<T> values)
            {
                auto copied = view.GetMany(position, values);
                position += copied;
                return copied;
            }
            View view;
            uint32_t position{};
        };
        selection_collections::IIterator<T> First()
        {
            return make<Iterator>(this->get_strong().template as<View>());
        }
        std::vector<Group> groups;
        uint32_t count{};
    };

    struct SelectedItemProperty : winrt::implements<SelectedItemProperty, Data::ICustomProperty>
    {
        mux::runtime::TypeName Type() { return { L"Object", winrt::Windows::UI::Xaml::Interop::TypeKind::Primitive }; }
        hstring Name() { return L"SelectedItem"; }
        bool CanRead() { return true; }
        bool CanWrite() { return false; }
        SelectionObject GetValue(SelectionObject const& target) { return target.as<Controls::SelectionModel>().SelectedItem(); }
        void SetValue(SelectionObject const&, SelectionObject const&) { throw hresult_illegal_method_call(); }
        SelectionObject GetIndexedValue(SelectionObject const&, SelectionObject const&) { throw hresult_illegal_method_call(); }
        void SetIndexedValue(SelectionObject const&, SelectionObject const&, SelectionObject const&) { throw hresult_illegal_method_call(); }
    };

    SelectionModel::SelectionModel()
    {
        // Parent is null for root node.
        m_rootNode = std::make_shared<SelectionNode>(this, nullptr /* parent */);
        // Parent is null for leaf node since it is shared. This is ok since we just
        // use the leaf as a placeholder and never ask stuff of it.
        m_leafNode = std::make_shared<SelectionNode>(this, nullptr /* parent */);
    }

    winrt::Windows::Foundation::IInspectable SelectionModel::Source() const
    {
        return m_rootNode->Source();
    }

    void SelectionModel::Source(winrt::Windows::Foundation::IInspectable const& value)
    {
        ClearSelection(true /* resetAnchor */, false /* raiseSelectionChanged */);
        m_rootNode->Source(value);
        OnSelectionChanged();
        RaisePropertyChanged(L"Source");
    }

    bool SelectionModel::SingleSelect() const
    {
        return m_singleSelect;
    }

    void SelectionModel::SingleSelect(bool value)
    {
        if (m_singleSelect != !!value)
        {
            m_singleSelect = value;
            auto selectedIndices = SelectedIndices();

            // Only update selection and raise SelectionChanged event when:
            // - we switch from SelectionMode::Multiple to SelectionMode::Single and
            // - more than one item was selected at the time of the switch
            if (value && selectedIndices && selectedIndices.Size() > 1)
            {
                // We want to be single select, so make sure there is only
                // one selected item.
                const auto firstSelectionIndexPath = selectedIndices.GetAt(0);
                ClearSelection(true /* resetAnchor */, false /*raiseSelectionChanged */);
                SelectWithPathImpl(firstSelectionIndexPath, true /* select */, true /* raiseSelectionChanged */);
            }

            RaisePropertyChanged(L"SingleSelect");
        }
    }

    Controls::IndexPath SelectionModel::AnchorIndex() const
    {
        Controls::IndexPath anchor = nullptr;
        if (m_rootNode->AnchorIndex() >= 0)
        {
            std::vector<int> path;
            auto current = m_rootNode;
            while (current && current->AnchorIndex() >= 0)
            {
                path.emplace_back(current->AnchorIndex());
                current = current->GetAt(current->AnchorIndex(), false);
            }

            anchor = winrt::make<IndexPath>(path);
        }

        return anchor;
    }

    void SelectionModel::AnchorIndex(Controls::IndexPath const& value)
    {
        if (value)
        {
            SelectionTreeHelper::TraverseIndexPath(
                m_rootNode,
                value,
                true, /* realizeChildren */
                [](std::shared_ptr<SelectionNode> currentNode, const Controls::IndexPath&, int, int childIndex)
            {
                currentNode->AnchorIndex(childIndex);
            }
            );
        }
        else
        {
            m_rootNode->AnchorIndex(-1);
        }

        RaisePropertyChanged(L"AnchorIndex");
    }

    Controls::IndexPath SelectionModel::SelectedIndex()
    {
        Controls::IndexPath selectedIndex = nullptr;
        auto selectedIndices = SelectedIndices();
        if (selectedIndices && selectedIndices.Size() > 0)
        {
            selectedIndex = selectedIndices.GetAt(0);
        }

        return selectedIndex;
    }

    void SelectionModel::SelectedIndex(Controls::IndexPath const& value)
    {
        if (!value)
        {
            ClearSelection();
            return;
        }
        const auto isSelected = IsSelectedAt(value);
        if (!isSelected || !isSelected.Value())
        {
            ClearSelection(true /* resetAnchor */, false /*raiseSelectionChanged */);
            SelectWithPathImpl(value, true /* select */, false /* raiseSelectionChanged */);
            OnSelectionChanged();
        }
    }

    winrt::Windows::Foundation::IInspectable SelectionModel::SelectedItem()
    {
        winrt::Windows::Foundation::IInspectable item = nullptr;
        auto selectedItems = SelectedItems();
        if (selectedItems && selectedItems.Size() > 0)
        {
            item = selectedItems.GetAt(0);
        }

        return item;
    }

    winrt::Windows::Foundation::Collections::IVectorView<winrt::Windows::Foundation::IInspectable> SelectionModel::SelectedItems()
    {
        if (!m_selectedItemsCached) m_selectedItemsCached = make<SelectionView<SelectionObject>>(m_rootNode);
        return m_selectedItemsCached;
    }

    // Whether item is the selected item. A boxed value (e.g. an int from a C# List<int>) is a new object on every read,
    // so the item is also matched by value: equal values have the same first index in the source that holds the selection,
    // which also matches when a later one of several equal values is selected.
    bool SelectionModel::IsSelectedItem(const winrt::Windows::Foundation::IInspectable& item)
    {
        std::shared_ptr<SelectionNode> selectedNode;
        if (m_rootNode->Source())
        {
            SelectionTreeHelper::Traverse(
                m_rootNode,
                false, /* realizeChildren */
                [&selectedNode](const SelectionTreeHelper::TreeWalkNodeInfo& currentInfo)
            {
                if (!selectedNode && currentInfo.Node->SelectedCount() > 0)
                {
                    selectedNode = currentInfo.Node;
                }
            });
        }

        if (selectedNode)
        {
            if (auto const source = selectedNode->ItemsSourceView())
            {
                const int selectedIndex = selectedNode->SelectedIndices().at(0);
                if (selectedIndex < 0 || selectedIndex >= source.Count())
                {
                    return false;
                }

                auto const selectedItem = source.GetAt(selectedIndex);
                if (selectedItem == item)
                {
                    return true;
                }

                try
                {
                    const int itemIndex = source.IndexOf(item);
                    return itemIndex >= 0 && itemIndex == source.IndexOf(selectedItem);
                }
                catch (winrt::hresult_not_implemented const&)
                {
                    // A custom ItemsSourceView may not implement IndexOfCore, so only the identity check applies.
                    return false;
                }
            }
        }
        return false;
    }

    winrt::Windows::Foundation::Collections::IVectorView<Controls::IndexPath> SelectionModel::SelectedIndices()
    {
        if (!m_selectedIndicesCached) m_selectedIndicesCached = make<SelectionView<Controls::IndexPath>>(m_rootNode);
        return m_selectedIndicesCached;
    }

    void SelectionModel::SetAnchorIndex(int32_t index)
    {
        AnchorIndex(winrt::make<IndexPath>(index));
    }

    void SelectionModel::SetAnchorIndex(int groupIndex, int itemIndex)
    {
        AnchorIndex(winrt::make<IndexPath>(groupIndex, itemIndex));
    }

    void SelectionModel::Select(int32_t index)
    {
        SelectImpl(index, true /* select */);
    }

    void SelectionModel::Select(int groupIndex, int itemIndex)
    {
        SelectWithGroupImpl(groupIndex, itemIndex, true /* select */);
    }

    void SelectionModel::SelectAt(Controls::IndexPath const& index)
    {
        SelectWithPathImpl(index, true /* select */, true /* raiseSelectionChanged */);
    }

    void SelectionModel::Deselect(int32_t index)
    {
        SelectImpl(index, false /* select */);
    }

    void SelectionModel::Deselect(int groupIndex, int itemIndex)
    {
        SelectWithGroupImpl(groupIndex, itemIndex, false /* select */);
    }

    void SelectionModel::DeselectAt(Controls::IndexPath const& index)
    {
        SelectWithPathImpl(index, false /* select */, true /* raiseSelectionChanged */);
    }

    winrt::Windows::Foundation::IReference<bool> SelectionModel::IsSelected(int index) const
    {
        if (index < 0) return false;
        auto isSelected = m_rootNode->IsSelectedWithPartial(index);
        return isSelected;
    }

    winrt::Windows::Foundation::IReference<bool> SelectionModel::IsSelected(int groupIndex, int itemIndex) const
    {
        if (groupIndex < 0 || itemIndex < 0) return false;
        winrt::Windows::Foundation::IReference<bool> isSelected = false;
        auto childNode = m_rootNode->GetAt(groupIndex, false /*realizeChild*/);
        if (childNode)
        {
            isSelected = childNode->IsSelectedWithPartial(itemIndex);
        }

        return isSelected;
    }

    winrt::Windows::Foundation::IReference<bool> SelectionModel::IsSelectedAt(Controls::IndexPath const& index) const
    {
        const auto path = index;
        if (!path) throw hresult_invalid_argument();
        bool isRealized = true;
        auto node = m_rootNode;
        for (int i = 0; i < path.GetSize() - 1; i++)
        {
            const auto childIndex = path.GetAt(i);
            node = node->GetAt(childIndex, false /* realizeChild */);
            if (!node)
            {
                isRealized = false;
                break;
            }
        }

        winrt::Windows::Foundation::IReference<bool> isSelected = false;
        if (isRealized)
        {
            const auto size = path.GetSize();
            if (size == 0)
            {
                isSelected = SelectionNode::ConvertToNullableBool(node->EvaluateIsSelectedBasedOnChildrenNodes());
            }
            else
            {
                isSelected = node->IsSelectedWithPartial(path.GetAt(size - 1));
            }
        }

        return isSelected;
    }

    void SelectionModel::SelectRangeFromAnchor(int32_t index)
    {
        SelectRangeFromAnchorImpl(index, true /* select */ );
    }

    void SelectionModel::SelectRangeFromAnchor(int endGroupIndex, int endItemIndex)
    {
        SelectRangeFromAnchorWithGroupImpl(endGroupIndex, endItemIndex, true /* select */);
    }

    void SelectionModel::SelectRangeFromAnchorTo(Controls::IndexPath const& index)
    {
        SelectRangeImpl(AnchorIndex(), index, true /* select */);
    }

    void SelectionModel::DeselectRangeFromAnchor(int32_t index)
    {
        SelectRangeFromAnchorImpl(index, false /* select */);
    }

    void SelectionModel::DeselectRangeFromAnchor(int endGroupIndex, int endItemIndex)
    {
        SelectRangeFromAnchorWithGroupImpl(endGroupIndex, endItemIndex, false /* select */);
    }

    void SelectionModel::DeselectRangeFromAnchorTo(Controls::IndexPath const& index)
    {
        SelectRangeImpl(AnchorIndex(), index, false /* select */);
    }

    void SelectionModel::SelectRange(Controls::IndexPath const& start, Controls::IndexPath const& end)
    {
        SelectRangeImpl(start, end, true /* select */);
    }

    void SelectionModel::DeselectRange(Controls::IndexPath const& start, Controls::IndexPath const& end)
    {
        SelectRangeImpl(start, end, false /* select */);
    }

    void SelectionModel::SelectAll()
    {
        SelectionTreeHelper::Traverse(
            m_rootNode,
            true, /* realizeChildren */
            [](const SelectionTreeHelper::TreeWalkNodeInfo& info)
        {
            if (info.Node->DataCount() > 0)
            {
                info.Node->SelectAll();
            }
        });

        OnSelectionChanged();
    }

    // This function assumes a flat list data source.
    // This allows us to avoid devirtualizing all the items.
    void SelectionModel::SelectAllFlat()
    {
        m_rootNode->SelectAll();
        OnSelectionChanged();
    }

    void SelectionModel::ClearSelection()
    {
        ClearSelection(true /*resetAnchor*/, true /* raiseSelectionChanged */);
    }

    mux::runtime::TypeName SelectionModel::Type()
    {
        auto outer = get_strong().as<winrt::Windows::Foundation::IInspectable>();
        mux::runtime::TypeName typeName;
        typeName.Kind = winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata;
        typeName.Name = winrt::get_class_name(outer);
        return typeName;
    }

    Data::ICustomProperty SelectionModel::GetCustomProperty(hstring const& name)
    {
        // SelectedItem is evaluated on demand by the binding engine.
        if (name == L"SelectedItem") return make<SelectedItemProperty>();
        return nullptr;
    }

    Data::ICustomProperty SelectionModel::GetIndexedProperty(hstring const&, mux::runtime::TypeName const&)
    {
        // No indexed properties exposed via ICustomPropertyProvider
        return nullptr;
    }

    hstring SelectionModel::GetStringRepresentation()
    {
        return L"SelectionModel";
    }

    winrt::event_token SelectionModel::PropertyChanged(Data::PropertyChangedEventHandler const& value)
    {
        return propertyChanged.add(value);
    }

    void SelectionModel::PropertyChanged(winrt::event_token const& token) noexcept
    {
        propertyChanged.remove(token);
    }

    event_token SelectionModel::ChildrenRequested(Requested const& handler)
    {
        auto token = requested.add(handler);
        requests.insert(token.value);
        return token;
    }

    void SelectionModel::ChildrenRequested(event_token token) noexcept
    {
        requests.erase(token.value);
        requested.remove(token);
    }

    void SelectionModel::OnPropertyChanged(winrt::hstring const& propertyName)
    {
        RaisePropertyChanged(propertyName);
    }

    void SelectionModel::RaisePropertyChanged(std::wstring_view const& name)
    {
        propertyChanged.notify(get_strong().as<Controls::SelectionModel>(), Data::PropertyChangedEventArgs(hstring{ name }));
    }

    void SelectionModel::OnSelectionInvalidatedDueToCollectionChange()
    {
        struct Restore
        {
            bool& flag;
            bool previous;
            ~Restore() { flag = previous; }
        } restore{ m_selectionInvalidatedDueToCollectionChange, m_selectionInvalidatedDueToCollectionChange };
        m_selectionInvalidatedDueToCollectionChange = true;
        OnSelectionChanged();
    }

    winrt::Windows::Foundation::IInspectable SelectionModel::ResolvePath(const winrt::Windows::Foundation::IInspectable& data, const Controls::IndexPath& dataIndexPath)
    {
        winrt::Windows::Foundation::IInspectable resolved = nullptr;
        // Raise ChildrenRequested event if there is a handler
        if (!requests.empty())
        {
            auto args = make_self<SelectionModelChildrenRequestedEventArgs>(data, dataIndexPath);
            try
            {
                requested.notify(get_strong().as<Controls::SelectionModel>(), args.as<Controls::SelectionModelChildrenRequestedEventArgs>());
                resolved = args->Children();
            }
            catch (...)
            {
                args->complete();
                throw;
            }
            args->complete();
        }
        else
        {
            // No handlers for ChildrenRequested event. If data is of type ItemsSourceView
            // or a type that can be used to create a ItemsSourceView using ItemsSourceView::CreateFrom, then we can
            // auto-resolve that as the child. If not, then we consider the value as a leaf. This is to
            // avoid having to provide the event handler for the most common scenarios. If the app dev does
            // not want this default behavior, they can provide the handler to override.
            if (data.try_as<Controls::ItemsSourceView>() ||
                data.try_as<Interop::IBindableVector>() ||
                data.try_as<winrt::Windows::Foundation::Collections::IIterable<winrt::Windows::Foundation::IInspectable>>() ||
                data.try_as<Interop::IBindableIterable>())
            {
                resolved = data;
            }
        }

        return resolved;
    }

    void SelectionModel::ClearSelection(bool resetAnchor, bool raiseSelectionChanged)
    {
        SelectionTreeHelper::Traverse(
            m_rootNode,
            false, /* realizeChildren */
            [](const SelectionTreeHelper::TreeWalkNodeInfo& info)
        {
            info.Node->Clear();
        });

        // SingleSelect and SelectedIndex can immediately query the cleared tree
        // before the replacement selection publishes its notification.
        m_selectedIndicesCached = nullptr;
        m_selectedItemsCached = nullptr;
        if (resetAnchor)
        {
            AnchorIndex(nullptr);
        }

        if (raiseSelectionChanged)
        {
            OnSelectionChanged();
        }
    }

    void SelectionModel::OnSelectionChanged()
    {
        m_selectedIndicesCached = nullptr;
        m_selectedItemsCached = nullptr;

        // Raise SelectionChanged event
        changed.notify(get_strong().as<Controls::SelectionModel>(), make<SelectionModelSelectionChangedEventArgs>());
        RaisePropertyChanged(L"SelectedIndex");
        RaisePropertyChanged(L"SelectedIndices");
        if (m_rootNode->Source())
        {
            RaisePropertyChanged(L"SelectedItem");
            RaisePropertyChanged(L"SelectedItems");
        }
    }

    void SelectionModel::SelectImpl(int index, bool select)
    {
        if (m_rootNode->IsSelected(index) != select)
        {
            if (m_singleSelect)
            {
                ClearSelection(true /*resetAnchor*/, false /* raiseSelectionChanged */);
            }
            const auto selected = m_rootNode->Select(index, select);
            if (selected)
            {
                AnchorIndex(winrt::make<IndexPath>(index));
            }
            OnSelectionChanged();
        }
    }

    void SelectionModel::SelectWithGroupImpl(int groupIndex, int itemIndex, bool select)
    {
        if (m_singleSelect)
        {
            ClearSelection(true /*resetAnchor*/, false /* raiseSelectionChanged */);
        }

        const auto childNode = m_rootNode->GetAt(groupIndex, true /* realize */);
        const auto selected = childNode->Select(itemIndex, select);
        if (selected)
        {
            AnchorIndex(winrt::make<IndexPath>(groupIndex, itemIndex));
        }

        OnSelectionChanged();
    }

    void SelectionModel::SelectWithPathImpl(const Controls::IndexPath& index, bool select, bool raiseSelectionChanged)
    {
        if (!index) throw hresult_invalid_argument();
        bool newSelection = true;

        // Handle single select differently as comparing indexpaths is faster
        if (m_singleSelect)
        {
            if (auto const selectedIndex = SelectedIndex())
            {
                // If paths are equal and we want to select, skip everything and do nothing
                if (select && selectedIndex.CompareTo(index) == 0)
                {
                    newSelection = false;
                }
            }
            else
            {
                // If we are in single select and selectedIndex is null, deselecting is not a new change.
                // Selecting something is a new change, so set flag to appropriate value here.
                newSelection = select;
            }
        }

        // Selection is actually different from previous one, so update.
        if (newSelection)
        {
            bool selected = false;
            // If we unselect something, raise event any way, otherwise changedSelection is false
            bool changedSelection = false;

            // We only need to clear selection by walking the data structure from the beginning when:
            // - we are in single selection mode and
            // - want to select something.
            //
            // If we want to unselect something we unselect it directly in TraverseIndexPath below and raise the SelectionChanged event
            // if required.
            if (m_singleSelect && select)
            {
                ClearSelection(true /*resetAnchor*/, false /* raiseSelectionChanged */);
            }

            SelectionTreeHelper::TraverseIndexPath(
                m_rootNode,
                index,
                true, /* realizeChildren */
                [&selected, &select, &changedSelection](std::shared_ptr<SelectionNode> currentNode, const Controls::IndexPath& path, int depth, int childIndex)
                {
                    if (depth == path.GetSize() - 1)
                    {
                        if (currentNode->IsSelected(childIndex) != select)
                        {
                            // Node has different value then we want to set, so lets update!
                            changedSelection = true;
                        }
                        selected = currentNode->Select(childIndex, select);
                    }
                }
            );

            if (selected)
            {
                AnchorIndex(index);
            }

            // The walk tree operation can change the indices, and the next time it get's read,
            // we would throw an exception. That's what we are preventing with next two lines
            m_selectedIndicesCached = nullptr;
            m_selectedItemsCached = nullptr;

            if (raiseSelectionChanged && changedSelection)
            {
                OnSelectionChanged();
            }
        }
    }

    void SelectionModel::SelectRangeFromAnchorImpl(int index, bool select)
    {
        int anchorIndex = 0;
        const auto anchor = AnchorIndex();
        if (anchor)
        {
            assert(anchor.GetSize() == 1);
            anchorIndex = anchor.GetAt(0);
        }

        const bool selected = m_rootNode->SelectRange(IndexRange(anchorIndex, index), select);
        if (selected)
        {
            OnSelectionChanged();
        }
    }

    void SelectionModel::SelectRangeFromAnchorWithGroupImpl(int endGroupIndex, int endItemIndex, bool select)
    {
        int startGroupIndex = 0;
        int startItemIndex = 0;
        auto anchorIndex = AnchorIndex();
        if (anchorIndex)
        {
            assert(anchorIndex.GetSize() == 2);
            startGroupIndex = anchorIndex.GetAt(0);
            startItemIndex = anchorIndex.GetAt(1);
        }

        // Make sure start > end
        if (startGroupIndex > endGroupIndex ||
            (startGroupIndex == endGroupIndex && startItemIndex > endItemIndex))
        {
            int temp = startGroupIndex;
            startGroupIndex = endGroupIndex;
            endGroupIndex = temp;
            temp = startItemIndex;
            startItemIndex = endItemIndex;
            endItemIndex = temp;
        }

        bool selected = false;
        for (int groupIdx = startGroupIndex; groupIdx <= endGroupIndex; groupIdx++)
        {
            const auto groupNode = m_rootNode->GetAt(groupIdx, true /* realizeChild */);
            const int startIndex = groupIdx == startGroupIndex ? startItemIndex : 0;
            const int endIndex = groupIdx == endGroupIndex ? endItemIndex : groupNode->DataCount() - 1;
            selected |= groupNode->SelectRange(IndexRange(startIndex, endIndex), select);
        }

        if (selected)
        {
            OnSelectionChanged();
        }
    }

    void SelectionModel::SelectRangeImpl(const Controls::IndexPath& start, const Controls::IndexPath& end, bool select)
    {
        if (!end) throw hresult_invalid_argument();
        auto winrtStart = start ? start : make<IndexPath>(std::vector<int32_t>(end.GetSize(), 0));
        auto winrtEnd = end;

        int32_t compareIndexPaths = winrtEnd.CompareTo(winrtStart);

        if (compareIndexPaths == 0)
        {
            if (select)
            {
                SelectAt(winrtStart);
            }
            else
            {
                DeselectAt(winrtStart);
            }
        }
        else
        {
            // Make sure start <= end
            if (compareIndexPaths == -1)
            {
                auto temp = winrtStart;
                winrtStart = winrtEnd;
                winrtEnd = temp;
            }

            // Note: Since we do not know the depth of the tree, we have to walk to each leaf
            SelectionTreeHelper::TraverseRangeRealizeChildren(
                m_rootNode,
                winrtStart,
                winrtEnd,
                [select](const SelectionTreeHelper::TreeWalkNodeInfo& info)
            {
                if (info.ParentNode && info.Node->DataCount() == 0)
                {
                    // Select only leaf nodes
                    info.ParentNode->Select(info.Path.GetAt(info.Path.GetSize() - 1), select);
                }
            });
        }

        OnSelectionChanged();
    }

    event_token SelectionModel::SelectionChanged(Changed const& handler) { return changed.add(handler); }

    void SelectionModel::SelectionChanged(event_token token) noexcept { changed.remove(token); }

    bool SelectionModel::SelectionInvalidatedDueToCollectionChange() const
    {
        return m_selectionInvalidatedDueToCollectionChange;
    }

    std::shared_ptr<SelectionNode> SelectionModel::SharedLeafNode() { return m_leafNode; }
}
