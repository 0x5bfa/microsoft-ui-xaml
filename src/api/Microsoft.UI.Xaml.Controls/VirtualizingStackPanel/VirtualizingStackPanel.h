// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VirtualizingStackPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct VirtualizingStackPanel : generated::VirtualizingStackPanelT<VirtualizingStackPanel>
    {
        static Axis DefaultOrientation() { return Axis::Vertical; }
        static Controls::VirtualizationMode DefaultVirtualizationMode() { return Controls::VirtualizationMode::Recycling; }

        Axis axis() override { return Orientation(); }
        bool regular() override { return AreScrollSnapPointsRegular(); }
        void OnCleanUpVirtualizedItem(Controls::CleanUpVirtualizedItemEventArgs const&);
        ItemLayout::Options options() override;
        Size MeasureOverride(Size const&) override;
        void changed(Property const&) override;
        void changing_root(bool) override;

    private:
        weak_ref<Controls::ItemsControl> virtualized;
        void set_virtualizing(Controls::ItemsControl const&);
    };
}
