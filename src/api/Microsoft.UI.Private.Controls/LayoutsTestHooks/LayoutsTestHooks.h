// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.LayoutsTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct LayoutsTestHooks : LayoutsTestHooksT<LayoutsTestHooks>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        using Order = Xaml::Controls::IndexBasedLayoutOrientation;
        using LayoutAnchorIndexChangedHandler = winrt::Windows::Foundation::TypedEventHandler<Object, Object>;
        inline static event<LayoutAnchorIndexChangedHandler> onLayoutAnchorIndexChanged;
        using LayoutAnchorOffsetChangedHandler = winrt::Windows::Foundation::TypedEventHandler<Object, Object>;
        inline static event<LayoutAnchorOffsetChangedHandler> onLayoutAnchorOffsetChanged;
        using LinedFlowLayoutSnappedAverageItemsPerLineChangedHandler = winrt::Windows::Foundation::TypedEventHandler<Object, Object>;
        inline static event<LinedFlowLayoutSnappedAverageItemsPerLineChangedHandler> onLinedFlowLayoutSnappedAverageItemsPerLineChanged;
        using LinedFlowLayoutInvalidatedHandler = winrt::Windows::Foundation::TypedEventHandler<Object, Controls::LayoutsTestHooksLinedFlowLayoutInvalidatedEventArgs>;
        inline static event<LinedFlowLayoutInvalidatedHandler> onLinedFlowLayoutInvalidated;
        using LinedFlowLayoutItemLockedHandler = winrt::Windows::Foundation::TypedEventHandler<Object, Controls::LayoutsTestHooksLinedFlowLayoutItemLockedEventArgs>;
        inline static event<LinedFlowLayoutItemLockedHandler> onLinedFlowLayoutItemLocked;
        static event_token LayoutAnchorIndexChanged(LayoutAnchorIndexChangedHandler const& value) { return onLayoutAnchorIndexChanged.add(value); }
        static void LayoutAnchorIndexChanged(event_token const& token) noexcept { onLayoutAnchorIndexChanged.remove(token); }
        static event_token LayoutAnchorOffsetChanged(LayoutAnchorOffsetChangedHandler const& value) { return onLayoutAnchorOffsetChanged.add(value); }
        static void LayoutAnchorOffsetChanged(event_token const& token) noexcept { onLayoutAnchorOffsetChanged.remove(token); }
        static event_token LinedFlowLayoutSnappedAverageItemsPerLineChanged(LinedFlowLayoutSnappedAverageItemsPerLineChangedHandler const& value) { return onLinedFlowLayoutSnappedAverageItemsPerLineChanged.add(value); }
        static void LinedFlowLayoutSnappedAverageItemsPerLineChanged(event_token const& token) noexcept { onLinedFlowLayoutSnappedAverageItemsPerLineChanged.remove(token); }
        static event_token LinedFlowLayoutInvalidated(LinedFlowLayoutInvalidatedHandler const& value) { return onLinedFlowLayoutInvalidated.add(value); }
        static void LinedFlowLayoutInvalidated(event_token const& token) noexcept { onLinedFlowLayoutInvalidated.remove(token); }
        static event_token LinedFlowLayoutItemLocked(LinedFlowLayoutItemLockedHandler const& value) { return onLinedFlowLayoutItemLocked.add(value); }
        static void LinedFlowLayoutItemLocked(event_token const& token) noexcept { onLinedFlowLayoutItemLocked.remove(token); }
        static Order GetLayoutForcedIndexBasedLayoutOrientation(Object const& layout);
        static void SetLayoutForcedIndexBasedLayoutOrientation(Object const& layout, Order const& forcedIndexBasedLayoutOrientation);
        static void ResetLayoutForcedIndexBasedLayoutOrientation(Object const& layout);
        static void LayoutInvalidateMeasure(Object const& layout, bool relayout);
        static int32_t GetLayoutLogItemIndex(Object const& layout);
        static void SetLayoutLogItemIndex(Object const& layout, int32_t itemIndex);
        static int32_t GetLayoutAnchorIndex(Object const& layout);
        static double GetLayoutAnchorOffset(Object const& layout);
        static int32_t GetLayoutFirstRealizedItemIndex(Object const& layout);
        static int32_t GetLayoutLastRealizedItemIndex(Object const& layout);
        static int32_t GetLinedFlowLayoutFirstFrozenItemIndex(Object const& linedFlowLayout);
        static int32_t GetLinedFlowLayoutLastFrozenItemIndex(Object const& linedFlowLayout);
        static double GetLinedFlowLayoutAverageItemAspectRatio(Object const& linedFlowLayout);
        static double GetLinedFlowLayoutRawAverageItemsPerLine(Object const& linedFlowLayout);
        static double GetLinedFlowLayoutSnappedAverageItemsPerLine(Object const& linedFlowLayout);
        static double GetLinedFlowLayoutForcedAverageItemsPerLineDivider(Object const& linedFlowLayout);
        static void SetLinedFlowLayoutForcedAverageItemsPerLineDivider(Object const& linedFlowLayout, double forcedAverageItemsPerLineDivider);
        static double GetLinedFlowLayoutForcedAverageItemAspectRatio(Object const& linedFlowLayout);
        static void SetLinedFlowLayoutForcedAverageItemAspectRatio(Object const& linedFlowLayout, double forcedAverageItemAspectRatio);
        static double GetLinedFlowLayoutForcedWrapMultiplier(Object const& linedFlowLayout);
        static void SetLinedFlowLayoutForcedWrapMultiplier(Object const& linedFlowLayout, double forcedWrapMultiplier);
        static bool GetLinedFlowLayoutIsFastPathSupported(Object const& linedFlowLayout);
        static void SetLinedFlowLayoutIsFastPathSupported(Object const& linedFlowLayout, bool isFastPathSupported);
        static int32_t GetLinedFlowLayoutLineIndex(Object const& linedFlowLayout, int32_t itemIndex);
        static void ClearLinedFlowLayoutItemAspectRatios(Object const& linedFlowLayout);
        static void UnlockLinedFlowLayoutItems(Object const& linedFlowLayout);
        static void NotifyLinedFlowLayoutItemLocked(Object const& sender, int32_t item, int32_t line);
        static void NotifyLinedFlowLayoutInvalidated(Object const& sender, Controls::LinedFlowLayoutInvalidationTrigger trigger);
        static void NotifyLinedFlowLayoutSnappedAverageItemsPerLineChanged(Object const& sender)
        {
            onLinedFlowLayoutSnappedAverageItemsPerLineChanged(sender, nullptr);
        }
    };
}
