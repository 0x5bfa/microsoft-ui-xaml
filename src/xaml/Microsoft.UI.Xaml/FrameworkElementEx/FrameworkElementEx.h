// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkElementEx.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/UIElementCollection/PanelChildren.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkElementEx : generated::FrameworkElementExT<FrameworkElementEx>
    {
        static double DefaultWidth();
        static double DefaultHeight();
        static double DefaultMaxWidth();
        static double DefaultMaxHeight();
        static Xaml::HorizontalAlignment DefaultHorizontalAlignment();
        static Xaml::VerticalAlignment DefaultVerticalAlignment();

        Controls::UIElementCollection Children();
        Visuals children() override;
        Object initial(Property const& key) override;
        Size measure_core(Size size) override;
        void arrange_core(Rect const& rect) override;

    private:
        mux::runtime::tracker_ref<Controls::UIElementCollection> collection{ tracking };
    };
}
