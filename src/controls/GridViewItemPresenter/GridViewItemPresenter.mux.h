// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.GridViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct GridViewItemPresenter : generated::GridViewItemPresenterT<GridViewItemPresenter>
    {
        static bool DefaultSelectionCheckMarkVisualEnabled() { return true; }
        static double DefaultDisabledOpacity() { return .3; }
        static double DefaultDragOpacity() { return .8; }
        static double DefaultReorderHintOffset() { return 16; }
        static Xaml::Thickness DefaultSelectedBorderThickness() { return { 2, 2, 2, 2 }; }
        static auto DefaultGridViewItemPresenterHorizontalContentAlignment() { return Xaml::HorizontalAlignment::Stretch; }
        static auto DefaultGridViewItemPresenterVerticalContentAlignment() { return Xaml::VerticalAlignment::Stretch; }
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        void replaced(Property const& key, Object const& old, Object const& value) override
        {
            ContentPresenter::replaced(key, old, value);
            if (&key == &GridViewItemPresenterHorizontalContentAlignmentDescriptor)
                update(HorizontalContentAlignmentDescriptor, Source::Inherited, value);
            if (&key == &GridViewItemPresenterVerticalContentAlignmentDescriptor)
                update(VerticalContentAlignmentDescriptor, Source::Inherited, value);
        }
    };
}
