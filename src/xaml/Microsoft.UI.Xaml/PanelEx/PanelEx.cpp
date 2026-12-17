// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_UIELEMENTLAYOUT)
    Object PanelEx::initial(Property const& key) { return initial_dimension(*this, key); }
    Size PanelEx::measure_core(Size size)
    {
        return measure_box(*this, size, [this](Size value) { return measure_panel(*this, value); });
    }
    void PanelEx::arrange_core(Rect const& rect)
    {
        arrange_box(*this, rect, [this](Size value) { return arrange_panel(*this, value); });
    }
#else
#include "PanelEx.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    double PanelEx::DefaultWidth() { return NAN; }

    double PanelEx::DefaultHeight() { return NAN; }

    double PanelEx::DefaultMaxWidth() { return INFINITY; }

    double PanelEx::DefaultMaxHeight() { return INFINITY; }

    Xaml::HorizontalAlignment PanelEx::DefaultHorizontalAlignment() { return Xaml::HorizontalAlignment::Stretch; }

    Xaml::VerticalAlignment PanelEx::DefaultVerticalAlignment() { return Xaml::VerticalAlignment::Stretch; }

    Controls::UIElementCollection PanelEx::Children() { return Controls::implementation::panel_children(*this, collection); }

    PanelEx::Visuals PanelEx::children() { return Controls::implementation::panel_snapshot(collection); }
}
#endif
