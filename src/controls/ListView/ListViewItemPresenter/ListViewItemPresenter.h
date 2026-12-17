// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ListViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ListViewItemPresenter : generated::ListViewItemPresenterT<ListViewItemPresenter>
    {
        static bool DefaultSelectionCheckMarkVisualEnabled();
        static bool DefaultSelectionIndicatorVisualEnabled();
        static double DefaultDisabledOpacity();
        static double DefaultDragOpacity();
        static double DefaultReorderHintOffset();
        static Xaml::Thickness DefaultSelectedBorderThickness();
        static Xaml::HorizontalAlignment DefaultListViewItemPresenterHorizontalContentAlignment();
        static Xaml::VerticalAlignment DefaultListViewItemPresenterVerticalContentAlignment();
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        void replaced(Property const& key, Object const& old, Object const& value) override;
    };
}
