// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/SelectionModel/SelectionModel.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/IndexPath/IndexPath.mux.h"

#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include <cassert>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Inclusive selection intervals are sorted and coalesced after each change.
    struct IndexRange
    {
        IndexRange() = default;
        IndexRange(int first, int last) : low(std::min(first, last)), high(std::max(first, last)) {}
        int Begin() const { return low; }
        int End() const { return high; }
        bool Contains(int index) const { return low <= index && index <= high; }
    private:
        int low{ -1 }, high{ -1 };
    };

    enum class SelectionState
    {
        Selected,
        NotSelected,
        PartiallySelected
    };

    // Each node tracks one level of the source and listens for its collection changes.
    class SelectionNode final : public std::enable_shared_from_this<SelectionNode>
    {
    public:
        SelectionNode(SelectionModel* manager, SelectionNode* parent);
        ~SelectionNode();

        winrt::Windows::Foundation::IInspectable Source();
        void Source(const winrt::Windows::Foundation::IInspectable& value);

        Controls::ItemsSourceView ItemsSourceView();
        int DataCount();
        int ChildrenNodeCount();
        int RealizedChildrenNodeCount();
        int AnchorIndex();
        void AnchorIndex(int value);
        std::shared_ptr<SelectionNode> GetAt(int index, bool realizeChild);

        int SelectedCount();
        winrt::Windows::Foundation::IReference<bool> IsSelectedWithPartial();
        winrt::Windows::Foundation::IReference<bool> IsSelectedWithPartial(int index);
        bool IsSelected(int index);
        int SelectedIndex();
        void SelectedIndex(int value);
        const std::vector<int>& SelectedIndices();
        bool Select(int index, bool select);
        bool ToggleSelect(int index);
        void SelectAll();
        void Clear();
        bool SelectRange(const IndexRange& range, bool select);
        SelectionState EvaluateIsSelectedBasedOnChildrenNodes();
        static winrt::Windows::Foundation::IReference<bool> ConvertToNullableBool(SelectionState isSelected);
        Controls::IndexPath IndexPath();

    private:
        void HookupCollectionChangedHandler();
        void UnhookCollectionChangedHandler();
        bool IsValidIndex(int index);
        void AddRange(const IndexRange& addRange, bool raiseOnSelectionChanged);
        void RemoveRange(const IndexRange& removeRange, bool raiseOnSelectionChanged);
        void ClearSelection();
        bool Select(int index, bool select, bool raiseOnSelectionChanged);
        void OnSourceListChanged(const winrt::Windows::Foundation::IInspectable& dataSource, const Interop::NotifyCollectionChangedEventArgs& args);
        bool OnItemsAdded(int index, int count);
        bool OnItemsRemoved(int index, int count);
        void OnSelectionChanged();
        static int64_t RangeLength(const IndexRange& range);
        static void AppendRangeAndMerge(std::vector<IndexRange>& ranges, int64_t begin, int64_t end);

        SelectionModel* m_manager;

        // Note that a node can contain children who are leaf as well as
        // children containing leaf entries.

        // For inner nodes (any node whose children are data sources)
        std::vector<std::shared_ptr<SelectionNode>> m_childrenNodes;
        // Don't take a ref.
        SelectionNode* m_parent { nullptr };

        // For parents of leaf nodes (any node whose children are not data sources).
        // Kept sorted by Begin, with no overlaps or adjacent ranges.
        std::vector<IndexRange> m_selected;

        mux::runtime::tracker_ref<winrt::Windows::Foundation::IInspectable> m_source;
        mux::runtime::tracker_ref<Controls::ItemsSourceView> m_dataSource;
        Controls::ItemsSourceView::CollectionChanged_revoker m_itemsSourceViewChanged{};

        int m_selectedCount{ 0 };
        std::vector<int> m_selectedIndicesCached;
        bool m_selectedIndicesCacheIsValid = false;
        int m_anchorIndex{ -1 };
        int m_realizedChildrenNodeCount{ 0 };
    };

    class SelectionTreeHelper
    {
    public:
        struct TreeWalkNodeInfo
        {
            TreeWalkNodeInfo(std::shared_ptr<SelectionNode> node, const Controls::IndexPath& indexPath, std::shared_ptr<SelectionNode> parent)
                : Node(node), Path(indexPath), ParentNode(parent) {}
            TreeWalkNodeInfo(std::shared_ptr<SelectionNode> node, const Controls::IndexPath& indexPath)
                : Node(node), Path(indexPath), ParentNode(nullptr) {}

            std::shared_ptr<SelectionNode> Node;
            Controls::IndexPath Path;
            std::shared_ptr<SelectionNode> ParentNode;
        };

        static void TraverseIndexPath(
            std::shared_ptr<SelectionNode> root,
            const Controls::IndexPath& path,
            bool realizeChildren,
            std::function<void(std::shared_ptr<SelectionNode>, const Controls::IndexPath&, int /*depth*/, int /*childIndex*/)> nodeAction);

        static void Traverse(
            std::shared_ptr<SelectionNode> root,
            bool realizeChildren,
            std::function<void(const TreeWalkNodeInfo&)> nodeAction);

        static void TraverseRangeRealizeChildren(
            std::shared_ptr<SelectionNode> root,
            const Controls::IndexPath& start,
            const Controls::IndexPath& end,
            std::function<void(const TreeWalkNodeInfo&)> nodeAction);

    private:
        static bool IsSubSet(const Controls::IndexPath& path, const Controls::IndexPath& subset);
        static Controls::IndexPath StartPath(const Controls::IndexPath& path, int length);
    };

}
