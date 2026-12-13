// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Panel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Panel : generated::PanelT<Panel>
    {
        Controls::UIElementCollection Children();
        Visuals children() override;
        Xaml::BrushTransition BackgroundTransition() { return backgroundTransition; }
        void BackgroundTransition(Xaml::BrushTransition const& value) { backgroundTransition = value; }
        Xaml::BrushTransition backgroundTransition{ nullptr };
        virtual Media::Brush BorderBrushProtected() { return outline.get(); }
        virtual void BorderBrushProtected(Media::Brush const& value) { outline.set(value); InvalidateMeasure(); }
        virtual Xaml::Thickness BorderThicknessProtected() { return thickness; }
        virtual void BorderThicknessProtected(Xaml::Thickness const& value) { thickness = value; InvalidateMeasure(); }
        virtual Controls::BackgroundSizing sizing() { return Controls::BackgroundSizing::InnerBorderEdge; }
        virtual Xaml::CornerRadius CornerRadiusProtected() { return radius; }
        virtual void CornerRadiusProtected(Xaml::CornerRadius const& value) { radius = value; InvalidateMeasure(); }
        mux::runtime::tracker_ref<Media::Brush> outline{ tracking };
        Xaml::Thickness thickness{};
        Xaml::CornerRadius radius{};
        void paint(Surface&, Rect const&, double) override;
        mux::runtime::tracker_ref<Controls::UIElementCollection> collection{ tracking };
    };
}
