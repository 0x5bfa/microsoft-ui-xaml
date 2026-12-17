// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_UIELEMENTLAYOUT)
    Object FrameworkElementEx::initial(Property const& key) { return initial_dimension(*this, key); }
    Size FrameworkElementEx::measure_core(Size size)
    {
        return measure_box(*this, size, [this](Size value) { return measure_panel(*this, value); });
    }
    void FrameworkElementEx::arrange_core(Rect const& rect)
    {
        arrange_box(*this, rect, [this](Size value) { return arrange_panel(*this, value); });
    }
#else
#include "FrameworkElementEx.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    double FrameworkElementEx::DefaultWidth() { return NAN; }

    double FrameworkElementEx::DefaultHeight() { return NAN; }

    double FrameworkElementEx::DefaultMaxWidth() { return INFINITY; }

    double FrameworkElementEx::DefaultMaxHeight() { return INFINITY; }

    Xaml::HorizontalAlignment FrameworkElementEx::DefaultHorizontalAlignment() { return Xaml::HorizontalAlignment::Stretch; }

    Xaml::VerticalAlignment FrameworkElementEx::DefaultVerticalAlignment() { return Xaml::VerticalAlignment::Stretch; }

    Controls::UIElementCollection FrameworkElementEx::Children() { return Controls::implementation::panel_children(*this, collection); }

    FrameworkElementEx::Visuals FrameworkElementEx::children() { return Controls::implementation::panel_snapshot(collection); }
}
#endif
