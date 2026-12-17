// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsRepeaterScrollHost.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::ScrollViewer ItemsRepeaterScrollHost::ScrollViewer() { return viewer.get(); }

    void ItemsRepeaterScrollHost::ScrollViewer(Controls::ScrollViewer const& value)
    {
            auto old = viewer.get();
            if (value == old) return;
            if (value) validate_child(value);
            viewer.set(value);
            if (old) orphan(old);
            if (value) adopt(value);
            InvalidateMeasure();
        }

    ItemsRepeaterScrollHost::Visuals ItemsRepeaterScrollHost::children() { return viewer.get() ? Visuals{ viewer.get() } : Visuals{}; }

    ItemsRepeaterScrollHost::Visual ItemsRepeaterScrollHost::CurrentAnchor() { return viewer.get() ? viewer.get().CurrentAnchor() : nullptr; }

    double ItemsRepeaterScrollHost::HorizontalAnchorRatio() { return horizontal; }

    void ItemsRepeaterScrollHost::HorizontalAnchorRatio(double value) { horizontal = value; }

    double ItemsRepeaterScrollHost::VerticalAnchorRatio() { return vertical; }

    void ItemsRepeaterScrollHost::VerticalAnchorRatio(double value) { vertical = value; }
}
