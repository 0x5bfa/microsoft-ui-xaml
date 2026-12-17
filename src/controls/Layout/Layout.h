// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Layout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Layout : generated::LayoutT<Layout>
    {
        using Size = winrt::Windows::Foundation::Size;
        using Context = Controls::LayoutContext;
        using Order = Controls::IndexBasedLayoutOrientation;
        void InitializeForContext(Context const&);
        void UninitializeForContext(Context const&);
        Size Measure(Context const&, Size const&);
        Size Arrange(Context const&, Size const&);
        hstring LayoutId() const;
        void LayoutId(hstring const& value);
        int32_t logItemIndex{ -1 }, firstRealized{ -1 }, lastRealized{ -1 };
        Controls::FlowLayoutAnchorInfo anchorInfo{ -1, -1. };
        std::optional<Order> forcedOrder;
        void SetLayoutAnchorInfoDbg(int index, double offset);
        Order IndexBasedLayoutOrientation();
        void SetIndexBasedLayoutOrientation(Order value);
        void InvalidateMeasure();
        void InvalidateArrange();
        virtual Controls::ItemCollectionTransitionProvider CreateDefaultItemTransitionProvider();
        void changed(Property const& key) override;
    private:
        hstring layoutId;
        Order order{ Order::None };
    };
}
