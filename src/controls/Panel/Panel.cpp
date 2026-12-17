// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_LAYOUTCONTROLS_1)
    void Panel::paint(Surface& dst, Rect const& r, double alpha)
    {
        dst.box(r, Background(), BorderBrushProtected(), BorderThicknessProtected(), alpha, CornerRadiusProtected(), sizing());
    }
#elif defined(WINUI_XAML_LAYOUTCONTROLS_2)
    Controls::UIElementCollection Panel::Children() { return panel_children(*this, collection); }
    Visuals Panel::children() { return panel_snapshot(collection); }
#else
#include "Controls.Panel.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::BrushTransition Panel::BackgroundTransition() { return backgroundTransition; }

    void Panel::BackgroundTransition(Xaml::BrushTransition const& value) { backgroundTransition = value; }

    Media::Brush Panel::BorderBrushProtected() { return outline.get(); }

    void Panel::BorderBrushProtected(Media::Brush const& value) { outline.set(value); InvalidateMeasure(); }

    Xaml::Thickness Panel::BorderThicknessProtected() { return thickness; }

    void Panel::BorderThicknessProtected(Xaml::Thickness const& value) { thickness = value; InvalidateMeasure(); }

    Controls::BackgroundSizing Panel::sizing() { return Controls::BackgroundSizing::InnerBorderEdge; }

    Xaml::CornerRadius Panel::CornerRadiusProtected() { return radius; }

    void Panel::CornerRadiusProtected(Xaml::CornerRadius const& value) { radius = value; InvalidateMeasure(); }
}
#endif
