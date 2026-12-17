// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/LayoutsTestHooks/LayoutsTestHooks.h"
#include "xaml/Microsoft.UI.Private.Controls/LayoutsTestHooks/LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs.h"
#include "xaml/Microsoft.UI.Private.Controls/LayoutsTestHooks/LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/LinedFlowLayout/LinedFlowLayout.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    using Layout = Xaml::Controls::implementation::Layout;
    using LinedFlowLayout = Xaml::Controls::implementation::LinedFlowLayout;

    template<typename T>
    static com_ptr<T> implementation_of(winrt::Windows::Foundation::IInspectable const& value)
    {
        if (auto typed = value.try_as<typename T::class_type>()) return get_self<T>(typed)->get_strong();
        return nullptr;
    }

    void LayoutsTestHooks::NotifyLinedFlowLayoutItemLocked(Object const& sender, int32_t item, int32_t line)
    {
        if (onLinedFlowLayoutItemLocked)
            onLinedFlowLayoutItemLocked(sender, make<LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs>(item, line));
    }

    void LayoutsTestHooks::NotifyLinedFlowLayoutInvalidated(Object const& sender, Controls::LinedFlowLayoutInvalidationTrigger trigger)
    {
        if (onLinedFlowLayoutInvalidated)
            onLinedFlowLayoutInvalidated(sender, make<LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs>(trigger));
    }

    Xaml::Controls::IndexBasedLayoutOrientation LayoutsTestHooks::GetLayoutForcedIndexBasedLayoutOrientation(
        Object const& layout)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            return instance->forcedOrder.value_or(Order::None);
        }

        return Xaml::Controls::IndexBasedLayoutOrientation::None;
    }

    void LayoutsTestHooks::SetLayoutForcedIndexBasedLayoutOrientation(
        Object const& layout,
        Order const& forcedIndexBasedLayoutOrientation)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            instance->forcedOrder = forcedIndexBasedLayoutOrientation;
        }
    }

    void LayoutsTestHooks::ResetLayoutForcedIndexBasedLayoutOrientation(
        Object const& layout)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            instance->forcedOrder.reset();
        }
    }

    void LayoutsTestHooks::LayoutInvalidateMeasure(
        Object const& layout,
        bool relayout)
    {
        if (relayout)
        {
            if (auto instance = implementation_of<LinedFlowLayout>(layout))
            {
                instance->InvalidateLayout();
                return;
            }
        }

        if (auto instance = implementation_of<Layout>(layout))
        {
            instance->InvalidateMeasure();
        }
    }

    int LayoutsTestHooks::GetLayoutLogItemIndex(
        Object const& layout)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            return instance->logItemIndex;
        }

        return -1;
    }

    void LayoutsTestHooks::SetLayoutLogItemIndex(
        Object const& layout,
        int logItemIndex)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            instance->logItemIndex = logItemIndex;
        }
    }

    int LayoutsTestHooks::GetLayoutAnchorIndex(
        Object const& layout)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            return instance->anchorInfo.Index;
        }

        return -1;
    }

    double LayoutsTestHooks::GetLayoutAnchorOffset(
        Object const& layout)
    {
        if (auto instance = implementation_of<Layout>(layout))
        {
            return instance->anchorInfo.Offset;
        }

        return -1.0;
    }

    int LayoutsTestHooks::GetLayoutFirstRealizedItemIndex(
        Object const& layout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(layout))
        {
            return instance->FirstRealizedItemIndexDbg();
        }
        if (auto instance = implementation_of<Layout>(layout)) return instance->firstRealized;
        return -1;
    }

    int LayoutsTestHooks::GetLayoutLastRealizedItemIndex(
        Object const& layout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(layout))
        {
            return instance->LastRealizedItemIndexDbg();
        }
        if (auto instance = implementation_of<Layout>(layout)) return instance->lastRealized;
        return -1;
    }

    int LayoutsTestHooks::GetLinedFlowLayoutFirstFrozenItemIndex(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->FirstFrozenItemIndexDbg();
        }

        return -1;
    }

    int LayoutsTestHooks::GetLinedFlowLayoutLastFrozenItemIndex(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->LastFrozenItemIndexDbg();
        }

        return -1;
    }

    double LayoutsTestHooks::GetLinedFlowLayoutAverageItemAspectRatio(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->AverageItemAspectRatioDbg();
        }

        return 0.0;
    }

    double LayoutsTestHooks::GetLinedFlowLayoutRawAverageItemsPerLine(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->RawAverageItemsPerLineDbg();
        }

        return 0.0;
    }

    double LayoutsTestHooks::GetLinedFlowLayoutSnappedAverageItemsPerLine(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->SnappedAverageItemsPerLineDbg();
        }

        return 0.0;
    }

    double LayoutsTestHooks::GetLinedFlowLayoutForcedAverageItemAspectRatio(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->ForcedAverageItemAspectRatioDbg();
        }

        return 0.0;
    }

    void LayoutsTestHooks::SetLinedFlowLayoutForcedAverageItemAspectRatio(
        Object const& linedFlowLayout,
        double forcedAverageItemAspectRatio)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            instance->ForcedAverageItemAspectRatioDbg(forcedAverageItemAspectRatio);
        }
    }

    double LayoutsTestHooks::GetLinedFlowLayoutForcedAverageItemsPerLineDivider(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->ForcedAverageItemsPerLineDividerDbg();
        }

        return 0.0;
    }

    void LayoutsTestHooks::SetLinedFlowLayoutForcedAverageItemsPerLineDivider(
        Object const& linedFlowLayout,
        double forcedAverageItemsPerLineDivider)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            instance->ForcedAverageItemsPerLineDividerDbg(forcedAverageItemsPerLineDivider);
        }
    }

    double LayoutsTestHooks::GetLinedFlowLayoutForcedWrapMultiplier(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->ForcedWrapMultiplierDbg();
        }

        return 0.0;
    }

    void LayoutsTestHooks::SetLinedFlowLayoutForcedWrapMultiplier(
        Object const& linedFlowLayout,
        double forcedWrapMultiplier)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            instance->ForcedWrapMultiplierDbg(forcedWrapMultiplier);
        }
    }

    bool LayoutsTestHooks::GetLinedFlowLayoutIsFastPathSupported(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->IsFastPathSupportedDbg();
        }

        return false;
    }

    void LayoutsTestHooks::SetLinedFlowLayoutIsFastPathSupported(
        Object const& linedFlowLayout,
        bool isFastPathSupported)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            instance->IsFastPathSupportedDbg(isFastPathSupported);
        }
    }

    int LayoutsTestHooks::GetLinedFlowLayoutLineIndex(
        Object const& linedFlowLayout,
        int itemIndex)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            return instance->GetLineIndexDbg(itemIndex);
        }

        return -1;
    }

    void LayoutsTestHooks::ClearLinedFlowLayoutItemAspectRatios(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            instance->ClearItemAspectRatios();
        }
    }

    void LayoutsTestHooks::UnlockLinedFlowLayoutItems(
        Object const& linedFlowLayout)
    {
        if (auto instance = implementation_of<LinedFlowLayout>(linedFlowLayout))
        {
            instance->UnlockItems();
        }
    }

    event_token LayoutsTestHooks::LayoutAnchorIndexChanged(LayoutAnchorIndexChangedHandler const& value) { return onLayoutAnchorIndexChanged.add(value); }

    void LayoutsTestHooks::LayoutAnchorIndexChanged(event_token const& token) noexcept { onLayoutAnchorIndexChanged.remove(token); }

    event_token LayoutsTestHooks::LayoutAnchorOffsetChanged(LayoutAnchorOffsetChangedHandler const& value) { return onLayoutAnchorOffsetChanged.add(value); }

    void LayoutsTestHooks::LayoutAnchorOffsetChanged(event_token const& token) noexcept { onLayoutAnchorOffsetChanged.remove(token); }

    event_token LayoutsTestHooks::LinedFlowLayoutSnappedAverageItemsPerLineChanged(LinedFlowLayoutSnappedAverageItemsPerLineChangedHandler const& value) { return onLinedFlowLayoutSnappedAverageItemsPerLineChanged.add(value); }

    void LayoutsTestHooks::LinedFlowLayoutSnappedAverageItemsPerLineChanged(event_token const& token) noexcept { onLinedFlowLayoutSnappedAverageItemsPerLineChanged.remove(token); }

    event_token LayoutsTestHooks::LinedFlowLayoutInvalidated(LinedFlowLayoutInvalidatedHandler const& value) { return onLinedFlowLayoutInvalidated.add(value); }

    void LayoutsTestHooks::LinedFlowLayoutInvalidated(event_token const& token) noexcept { onLinedFlowLayoutInvalidated.remove(token); }

    event_token LayoutsTestHooks::LinedFlowLayoutItemLocked(LinedFlowLayoutItemLockedHandler const& value) { return onLinedFlowLayoutItemLocked.add(value); }

    void LayoutsTestHooks::LinedFlowLayoutItemLocked(event_token const& token) noexcept { onLinedFlowLayoutItemLocked.remove(token); }

    void LayoutsTestHooks::NotifyLinedFlowLayoutSnappedAverageItemsPerLineChanged(Object const& sender)
    {
        onLinedFlowLayoutSnappedAverageItemsPerLineChanged(sender, nullptr);
    }
}
