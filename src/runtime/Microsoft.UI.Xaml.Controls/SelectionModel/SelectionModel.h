// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectionModel.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    class SelectionNode;
    struct SelectionModel : mux::runtime::Tracked<SelectionModel,
        SelectionModelT<SelectionModel, Data::ICustomPropertyProvider, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        SelectionModel();
        using Changed = winrt::Windows::Foundation::TypedEventHandler<Controls::SelectionModel, Controls::SelectionModelSelectionChangedEventArgs>;
        using Requested = winrt::Windows::Foundation::TypedEventHandler<Controls::SelectionModel, Controls::SelectionModelChildrenRequestedEventArgs>;
        event_token SelectionChanged(Changed const& handler) { return changed.add(handler); }
        void SelectionChanged(event_token token) noexcept { changed.remove(token); }
        event_token ChildrenRequested(Requested const& handler);
        void ChildrenRequested(event_token token) noexcept;

        winrt::Windows::Foundation::IInspectable Source() const;
        void Source(winrt::Windows::Foundation::IInspectable const& value);

        bool SingleSelect() const;
        void SingleSelect(bool value);

        Controls::IndexPath AnchorIndex() const;
        void AnchorIndex(Controls::IndexPath const& value);

        Controls::IndexPath SelectedIndex();
        void SelectedIndex(Controls::IndexPath const& value);

        winrt::Windows::Foundation::IInspectable SelectedItem();
        winrt::Windows::Foundation::Collections::IVectorView<winrt::Windows::Foundation::IInspectable> SelectedItems();
        winrt::Windows::Foundation::Collections::IVectorView<Controls::IndexPath> SelectedIndices();

        void SetAnchorIndex(int32_t index);
        void SetAnchorIndex(int groupIndex, int itemIndex);

        void Select(int32_t index);
        void Select(int groupIndex, int itemIndex);
        void SelectAt(Controls::IndexPath const& index);

        void Deselect(int32_t index);
        void Deselect(int groupIndex, int itemIndex);
        void DeselectAt(Controls::IndexPath const& index);

        winrt::Windows::Foundation::IReference<bool> IsSelected(int index) const;
        winrt::Windows::Foundation::IReference<bool> IsSelected(int groupIndex, int itemIndex) const;
        winrt::Windows::Foundation::IReference<bool> IsSelectedAt(Controls::IndexPath const& index) const;

        void SelectRangeFromAnchor(int32_t index);
        void SelectRangeFromAnchor(int groupIndex, int itemIndex);
        void SelectRangeFromAnchorTo(Controls::IndexPath const& index);

        void DeselectRangeFromAnchor(int32_t index);
        void DeselectRangeFromAnchor(int groupIndex, int itemIndex);
        void DeselectRangeFromAnchorTo(Controls::IndexPath const& index);

        void SelectRange(Controls::IndexPath const& start, Controls::IndexPath const& end);
        void DeselectRange(Controls::IndexPath const& start, Controls::IndexPath const& end);

        void SelectAll();
        void SelectAllFlat();
        void ClearSelection();

        mux::runtime::TypeName Type();
        Data::ICustomProperty GetCustomProperty(hstring const& name);
        Data::ICustomProperty GetIndexedProperty(hstring const& name, mux::runtime::TypeName const& type);
        hstring GetStringRepresentation();

        winrt::event_token PropertyChanged(Data::PropertyChangedEventHandler const& value);
        void PropertyChanged(winrt::event_token const& token) noexcept;

        void OnPropertyChanged(winrt::hstring const& propertyName);

        bool SelectionInvalidatedDueToCollectionChange() const
        {
            return m_selectionInvalidatedDueToCollectionChange;
        }

        bool IsSelectedItem(const winrt::Windows::Foundation::IInspectable& item);
        winrt::Windows::Foundation::IInspectable ResolvePath(const winrt::Windows::Foundation::IInspectable& data, const Controls::IndexPath& dataIndexPath);
        void OnSelectionInvalidatedDueToCollectionChange();
        std::shared_ptr<SelectionNode> SharedLeafNode() { return m_leafNode; }
        void ClearSelection(bool resetAnchor, bool raiseSelectionChanged);

    private:
        void RaisePropertyChanged(std::wstring_view const& name);
        void OnSelectionChanged();

        void SelectImpl(int index, bool select);
        void SelectWithGroupImpl(int groupIndex, int itemIndex, bool select);
        void SelectWithPathImpl(const Controls::IndexPath& index, bool select, bool raiseSelectionChanged);
        void SelectRangeFromAnchorImpl(int index, bool select);
        void SelectRangeFromAnchorWithGroupImpl(int groupIndex, int itemIndex, bool select);
        void SelectRangeImpl(const Controls::IndexPath& start, const Controls::IndexPath& end, bool select);

        std::shared_ptr<SelectionNode> m_rootNode{ nullptr };
        bool m_singleSelect{ false };

        bool m_selectionInvalidatedDueToCollectionChange{ false };

        winrt::Windows::Foundation::Collections::IVectorView<Controls::IndexPath> m_selectedIndicesCached{ nullptr };
        winrt::Windows::Foundation::Collections::IVectorView<winrt::Windows::Foundation::IInspectable> m_selectedItemsCached{ nullptr };

        mux::runtime::CollectionEvent<Data::PropertyChangedEventHandler> propertyChanged{ tracking };
        mux::runtime::CollectionEvent<Changed> changed{ tracking };
        mux::runtime::CollectionEvent<Requested> requested{ tracking };
        std::set<int64_t> requests;
        std::shared_ptr<SelectionNode> m_leafNode;
    };
}
