// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.UniformGridLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct UniformGridLayout : generated::UniformGridLayoutT<UniformGridLayout>
    {
        UniformGridLayout() { SetIndexBasedLayoutOrientation(Order::TopToBottom); }
        static int32_t DefaultMaximumRowsOrColumns() { return -1; }
        Size MeasureOverride(TypedContext const&, Size const&) override;
        Size ArrangeOverride(TypedContext const&, Size const&) override;
        void changed(Property const& key) override
        {
            SetIndexBasedLayoutOrientation(Orientation() == Controls::Orientation::Horizontal ?
                Order::TopToBottom : Order::LeftToRight);
            Layout::changed(key);
        }
    };
}
