// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBar.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // Measure ancestors naturally, then measure the last item in the larger of the
    // inline and overflow slots. Choose the visible suffix from these final sizes.
    BreadcrumbLayout::Size BreadcrumbLayout::MeasureOverride(TypedContext const& context, Size const& availableSize)
    {
        const auto children = context.Children();
        const int itemCount = static_cast<int>(children.Size());

        // Preparing a new last item can change the previous last item's template.
        const Xaml::UIElement lastItem = itemCount > 1 ? children.GetAt(itemCount - 1) : nullptr;

        // Keep ancestor measure constraints stable across resizes, including repeated zero-width layouts.
        const Size naturalSize(
            availableSize.Width > 0 ? INFINITY : 0,
            availableSize.Height);
        int oversizedAncestor = -1;
        float ancestorsWidth{};
        float ellipsisWidth{};

        // The first item is the overflow button; its measured width is the cost of hiding ancestors.
        if (itemCount > 0)
        {
            children.GetAt(0).Measure(availableSize);
            ellipsisWidth = children.GetAt(0).DesiredSize().Width;
        }

        for (int i = 1; i < itemCount - 1; ++i)
        {
            const auto item = children.GetAt(i);
            item.Measure(naturalSize);
            const auto desiredSize = item.DesiredSize();
            ancestorsWidth += std::min(desiredSize.Width, availableSize.Width);

            if (desiredSize.Width > availableSize.Width)
            {
                oversizedAncestor = i;
            }
        }

        // Leave the last item measured at the same constraint used to decide overflow.
        // If its desired size does not change, the visibility decision stays valid too.
        float lastItemWidth = std::max(0.0f, availableSize.Width - std::min(ancestorsWidth, ellipsisWidth));
        Size lastItemSize{};

        if (lastItem)
        {
            lastItem.Measure(Size(lastItemWidth, availableSize.Height));
            lastItemSize = lastItem.DesiredSize();
        }

        m_ellipsisIsRendered = ancestorsWidth > ellipsisWidth &&
            ancestorsWidth + lastItemSize.Width > availableSize.Width;
        m_firstRenderedItemIndexAfterEllipsis = itemCount > 0 ? itemCount - 1 : 0;
        bool constrainedAncestor{};

        if (m_ellipsisIsRendered)
        {
            m_firstRenderedItemIndexAfterEllipsis = GetFirstBreadcrumbBarItemToArrange(children, availableSize, constrainedAncestor);
        }
        else if (oversizedAncestor >= 0)
        {
            // An oversized ancestor can still be visible alongside zero-width items.
            children.GetAt(oversizedAncestor).Measure(availableSize);
            constrainedAncestor = true;
        }

        if (constrainedAncestor)
        {
            ancestorsWidth = 0;

            for (int i = 1; i < itemCount - 1; ++i)
            {
                ancestorsWidth += std::min(children.GetAt(i).DesiredSize().Width, availableSize.Width);
            }

            const float updatedWidth = std::max(0.0f, availableSize.Width - std::min(ancestorsWidth, ellipsisWidth));

            if (updatedWidth != lastItemWidth)
            {
                lastItem.Measure(Size(updatedWidth, availableSize.Height));
                lastItemSize = lastItem.DesiredSize();
            }

            m_ellipsisIsRendered = ancestorsWidth > ellipsisWidth &&
                ancestorsWidth + lastItemSize.Width > availableSize.Width;

            if (!m_ellipsisIsRendered)
            {
                m_firstRenderedItemIndexAfterEllipsis = itemCount - 1;
            }
        }

        // Width constraints can also reduce height (for example, in a Viewbox).
        // Only the final sizes of visible items should reserve vertical space.
        const int firstItemToRender = m_ellipsisIsRendered ? m_firstRenderedItemIndexAfterEllipsis : 1;
        return Size(ancestorsWidth + lastItemSize.Width, GetBreadcrumbBarItemsHeight(children, firstItemToRender));
    }

    int BreadcrumbLayout::GetFirstBreadcrumbBarItemToArrange(
        Children const& children,
        Size const& availableSize,
        bool& constrainedAncestor)
    {
        const int itemCount = static_cast<int>(children.Size());
        float accumLength = children.GetAt(itemCount - 1).DesiredSize().Width +
            children.GetAt(0).DesiredSize().Width;

        for (int i = itemCount - 2; i >= 1; --i)
        {
            const auto item = children.GetAt(i);
            float itemWidth = item.DesiredSize().Width;

            if (accumLength == 0 && itemWidth > availableSize.Width)
            {
                item.Measure(availableSize);
                itemWidth = item.DesiredSize().Width;
                constrainedAncestor = true;
            }

            float newAccumLength = accumLength + std::min(itemWidth, availableSize.Width);

            if (newAccumLength > availableSize.Width)
            {
                return i + 1;
            }

            accumLength = newAccumLength;
        }

        return 1;
    }

    float BreadcrumbLayout::GetBreadcrumbBarItemsHeight(Children const& children, int firstItemToRender)
    {
        float maxElementHeight{};

        if (m_ellipsisIsRendered)
        {
            maxElementHeight = children.GetAt(0).DesiredSize().Height;
        }

        const int itemCount = static_cast<int>(children.Size());

        for (int i = firstItemToRender; i < itemCount; ++i)
        {
            maxElementHeight = std::max(maxElementHeight, children.GetAt(i).DesiredSize().Height);
        }

        return maxElementHeight;
    }

    BreadcrumbLayout::Size BreadcrumbLayout::ArrangeOverride(TypedContext const& context, Size const& finalSize)
    {
        auto children = context.Children();
        auto bar = m_bar.get();
        auto count = int(children.Size());
        bool rtl = bar && bar.FlowDirection() == Xaml::FlowDirection::RightToLeft;
        bool overflow = m_ellipsisIsRendered && count > 1;
        int first = overflow ? std::clamp(m_firstRenderedItemIndexAfterEllipsis, 1, count - 1) : 1;
        float height = count ? GetBreadcrumbBarItemsHeight(children, first) : 0;
        float offset{};
        for (int index = 0; index < count; ++index)
        {
            auto item = children.GetAt(index);
            if (index == 0 ? !overflow : index < first)
            {
                item.Arrange({});
                continue;
            }
            auto width = item.DesiredSize().Width;
            item.Arrange({ rtl ? finalSize.Width - offset - width : offset, 0, width, height });
            offset += width;
        }
        if (bar) get_self<BreadcrumbBar>(bar)->Arranged(first, overflow);
        return finalSize;
    }
}
