// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.LinedFlowLayoutItemsInfoRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct LinedFlowLayoutItemsInfoRequestedEventArgs : mux::runtime::Tracked<LinedFlowLayoutItemsInfoRequestedEventArgs,
        LinedFlowLayoutItemsInfoRequestedEventArgsT<LinedFlowLayoutItemsInfoRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    public:
        LinedFlowLayoutItemsInfoRequestedEventArgs(
            Controls::LinedFlowLayout const& linedFlowLayout,
            int itemsRangeStartIndex,
            int itemsRangeRequestedLength);

        int32_t ItemsRangeStartIndex();
        int32_t ItemsRangeRequestedLength();
        double MinWidth();
        double MaxWidth();
        void ItemsRangeStartIndex(int32_t value);
        void MinWidth(double value);
        void MaxWidth(double value);
        void SetDesiredAspectRatios(winrt::array_view<double const> const& values);
        void SetMinWidths(winrt::array_view<double const> const& values);
        void SetMaxWidths(winrt::array_view<double const> const& values);

        int ItemsRangeLength();
        void ResetLinedFlowLayout();;

    private:
        void SetItemsRangeEstablishedLength(int value);

        int m_itemsRangeStartIndex{};
        int m_itemsRangeRequestedStartIndex{};
        int m_itemsRangeEstablishedLength{};
        int m_itemsRangeLength{};
        int m_itemsRangeRequestedLength{};
        double m_minWidth{ -1.0 };
        double m_maxWidth{ -1.0 };
        mux::runtime::tracker_ref<Controls::LinedFlowLayout> m_linedFlowLayout{ tracking };
    };
}
