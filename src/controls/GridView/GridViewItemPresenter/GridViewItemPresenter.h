// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.GridViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct GridViewItemPresenter : generated::GridViewItemPresenterT<GridViewItemPresenter>
    {
        static bool DefaultSelectionCheckMarkVisualEnabled();
        static double DefaultDisabledOpacity();
        static double DefaultDragOpacity();
        static double DefaultReorderHintOffset();
        static Xaml::Thickness DefaultSelectedBorderThickness();
        static Xaml::HorizontalAlignment DefaultGridViewItemPresenterHorizontalContentAlignment();
        static Xaml::VerticalAlignment DefaultGridViewItemPresenterVerticalContentAlignment();
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        void replaced(Property const& key, Object const& old, Object const& value) override;
    };
}
