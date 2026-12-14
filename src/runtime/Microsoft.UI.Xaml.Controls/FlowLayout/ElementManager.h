// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "OrientationBasedMeasures.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Internal component for layout to keep track of elements and
    // help with collection changes.
    class ElementManager final
    {
    public:
        ElementManager(mux::runtime::Lifetime& owner, bool useLayoutBounds = true) : m_owner(owner), m_useLayoutBounds(useLayoutBounds), m_context(owner) { }

        void SetContext(const Controls::VirtualizingLayoutContext& virtualContext);
        void ResetIsVirtualizingContextCache();

        void OnBeginMeasure(const ScrollOrientation& orientation);

        int GetFirstRealizedDataIndex() const;
        int GetRealizedElementCount() const ;
        Xaml::UIElement GetAt(int realizedIndex);

        void Add(const Xaml::UIElement& element, int dataIndex);
        void Insert(int realizedIndex, int dataIndex, const Xaml::UIElement& element);
        void ClearRealizedRange(int realizedIndex, int count);
        void DiscardElementsOutsideWindow(bool forward, int startIndex);
        void ClearRealizedRange();

        winrt::Windows::Foundation::Rect GetLayoutBoundsForDataIndex(int dataIndex) const;
        void SetLayoutBoundsForDataIndex(int dataIndex, const winrt::Windows::Foundation::Rect& bounds);

        winrt::Windows::Foundation::Rect GetLayoutBoundsForRealizedIndex(int realizedIndex) const;
        void SetLayoutBoundsForRealizedIndex(int realizedIndex, const winrt::Windows::Foundation::Rect& bounds);

        bool IsLayoutBoundsForRealizedIndexSet(int realizedIndex) const;

        bool IsDataIndexRealized(int index) const;
        bool IsIndexValidInData(int currentIndex) const;

        Xaml::UIElement GetRealizedElement(int dataIndex);
        void EnsureElementRealized(bool forward, int dataIndex, const std::wstring_view& layoutId);

        bool IsWindowConnected(const winrt::Windows::Foundation::Rect& window, const ScrollOrientation& orientation, bool scrollOrientationSameAsFlow) const;
        void DataSourceChanged(const winrt::Windows::Foundation::IInspectable& source, Interop::NotifyCollectionChangedEventArgs const& args);

        // we do not want copies of this type
        ElementManager(const ElementManager& that) = delete;
        ElementManager& operator=(const ElementManager& other) = delete;

        int GetElementDataIndex(const Xaml::UIElement& suggestedAnchor) const;
        int GetDataIndexFromRealizedRangeIndex(int rangeIndex) const;
        int GetRealizedRangeIndexFromDataIndex(int dataIndex) const;

    private:
        void DiscardElementsOutsideWindow(const winrt::Windows::Foundation::Rect& window, const ScrollOrientation& orientation);
        static bool Intersects(const winrt::Windows::Foundation::Rect& lhs, const winrt::Windows::Foundation::Rect& rhs, const ScrollOrientation& orientation);

        void OnItemsAdded(int index, int count);
        void OnItemsRemoved(int index, int count);

        bool IsVirtualizingContext() const;

        mux::runtime::Lifetime& m_owner;

        bool m_useLayoutBounds{ false };
        using Element = mux::runtime::tracker_ref<Xaml::UIElement>;
        std::unique_ptr<Element> Track(Xaml::UIElement const& value)
        {
            if (!value) return {};
            auto entry = std::make_unique<Element>(m_owner);
            entry->set(value);
            return entry;
        }
        std::vector<std::unique_ptr<Element>> m_realizedElements;
        std::vector<winrt::Windows::Foundation::Rect> m_realizedElementLayoutBounds;
        int m_firstRealizedDataIndex{ -1 };
        mux::runtime::tracker_ref<Controls::VirtualizingLayoutContext> m_context;
        mutable std::optional<bool> m_isVirtualizingContext;

        static constexpr winrt::Windows::Foundation::Rect InvalidBounds{ -1.0f, -1.0f, -1.0f, -1.0f };
    };
}
