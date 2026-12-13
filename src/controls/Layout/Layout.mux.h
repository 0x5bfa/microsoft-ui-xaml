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
        Order IndexBasedLayoutOrientation() { return order; }
        void SetIndexBasedLayoutOrientation(Order value) { order = value; }
        void InvalidateMeasure();
        void InvalidateArrange();
        virtual Controls::ItemCollectionTransitionProvider CreateDefaultItemTransitionProvider() { return nullptr; }
        void changed(Property const& key) override
        {
            DependencyObject::changed(key);
            InvalidateMeasure();
        }
    private:
        Order order{ Order::None };
    };
}
