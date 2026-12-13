// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SplitView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SplitView : generated::SplitViewT<SplitView>
    {
        static double DefaultOpenPaneLength() { return 320; }
        static double DefaultCompactPaneLength() { return 48; }
        Object initial(Property const&) override;
        Visuals children() override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void refresh_lengths();
        mux::runtime::tracker_ref<Primitives::SplitViewTemplateSettings> settings{ tracking };
    };
}
