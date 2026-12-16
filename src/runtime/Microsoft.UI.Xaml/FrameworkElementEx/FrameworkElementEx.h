// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "FrameworkElementEx.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/UIElementCollection/PanelChildren.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct FrameworkElementEx : generated::FrameworkElementExT<FrameworkElementEx>
    {
        static double DefaultWidth() { return NAN; }
        static double DefaultHeight() { return NAN; }
        static double DefaultMaxWidth() { return INFINITY; }
        static double DefaultMaxHeight() { return INFINITY; }
        static Xaml::HorizontalAlignment DefaultHorizontalAlignment() { return Xaml::HorizontalAlignment::Stretch; }
        static Xaml::VerticalAlignment DefaultVerticalAlignment() { return Xaml::VerticalAlignment::Stretch; }

        Controls::UIElementCollection Children() { return Controls::implementation::panel_children(*this, collection); }
        Visuals children() override { return Controls::implementation::panel_snapshot(collection); }
        Object initial(Property const& key) override;
        Size measure_core(Size size) override;
        void arrange_core(Rect const& rect) override;

    private:
        mux::runtime::tracker_ref<Controls::UIElementCollection> collection{ tracking };
    };
}
