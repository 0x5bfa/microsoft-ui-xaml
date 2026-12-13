// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ListViewItemPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ListViewItemPresenter : generated::ListViewItemPresenterT<ListViewItemPresenter>
    {
        static bool DefaultSelectionCheckMarkVisualEnabled() { return true; }
        static bool DefaultSelectionIndicatorVisualEnabled() { return true; }
        static double DefaultDisabledOpacity() { return .3; }
        static double DefaultDragOpacity() { return .8; }
        static double DefaultReorderHintOffset() { return 10; }
        static Xaml::Thickness DefaultSelectedBorderThickness() { return { 2, 2, 2, 2 }; }
        static auto DefaultListViewItemPresenterHorizontalContentAlignment() { return Xaml::HorizontalAlignment::Stretch; }
        static auto DefaultListViewItemPresenterVerticalContentAlignment() { return Xaml::VerticalAlignment::Stretch; }
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        void replaced(Property const& key, Object const& old, Object const& value) override
        {
            ContentPresenter::replaced(key, old, value);
            if (&key == &ListViewItemPresenterHorizontalContentAlignmentDescriptor)
                update(HorizontalContentAlignmentDescriptor, Source::Inherited, value);
            if (&key == &ListViewItemPresenterVerticalContentAlignmentDescriptor)
                update(VerticalContentAlignmentDescriptor, Source::Inherited, value);
        }
    };
}
