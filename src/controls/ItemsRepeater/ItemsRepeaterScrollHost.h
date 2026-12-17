// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsRepeaterScrollHost.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeaterScrollHost : generated::ItemsRepeaterScrollHostT<ItemsRepeaterScrollHost>
    {
        Controls::ScrollViewer ScrollViewer();
        void ScrollViewer(Controls::ScrollViewer const& value);
        Visuals children() override;
        Visual CurrentAnchor();
        double HorizontalAnchorRatio();
        void HorizontalAnchorRatio(double value);
        double VerticalAnchorRatio();
        void VerticalAnchorRatio(double value);
        double horizontal{ NAN }, vertical{};
        mux::runtime::tracker_ref<Controls::ScrollViewer> viewer{ tracking };
    };
}
