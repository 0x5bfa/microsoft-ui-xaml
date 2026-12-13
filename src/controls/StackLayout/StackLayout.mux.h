// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.StackLayout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct StackLayout : generated::StackLayoutT<StackLayout>
    {
        StackLayout() { SetIndexBasedLayoutOrientation(Order::TopToBottom); }
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
        static bool DefaultIsVirtualizationEnabled() { return true; }
        Size MeasureOverride(TypedContext const&, Size const&) override;
        Size ArrangeOverride(TypedContext const&, Size const&) override;
        void changed(Property const& key) override
        {
            SetIndexBasedLayoutOrientation(Orientation() == Controls::Orientation::Vertical ?
                Order::TopToBottom : Order::LeftToRight);
            Layout::changed(key);
        }
    };
}
