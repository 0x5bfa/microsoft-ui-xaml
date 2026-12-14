// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsRepeaterScrollHost.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeaterScrollHost : generated::ItemsRepeaterScrollHostT<ItemsRepeaterScrollHost>
    {
        Controls::ScrollViewer ScrollViewer() { return viewer.get(); }
        void ScrollViewer(Controls::ScrollViewer const& value)
        {
            auto old = viewer.get();
            if (value == old) return;
            if (value) validate_child(value);
            viewer.set(value);
            if (old) orphan(old);
            if (value) adopt(value);
            InvalidateMeasure();
        }
        Visuals children() override { return viewer.get() ? Visuals{ viewer.get() } : Visuals{}; }
        Visual CurrentAnchor() { return viewer.get() ? viewer.get().CurrentAnchor() : nullptr; }
        double HorizontalAnchorRatio() { return horizontal; }
        void HorizontalAnchorRatio(double value) { horizontal = value; }
        double VerticalAnchorRatio() { return vertical; }
        void VerticalAnchorRatio(double value) { vertical = value; }
        double horizontal{ NAN }, vertical{};
        mux::runtime::tracker_ref<Controls::ScrollViewer> viewer{ tracking };
    };
}
