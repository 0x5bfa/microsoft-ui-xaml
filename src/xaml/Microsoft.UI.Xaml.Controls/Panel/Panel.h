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
        Xaml::BrushTransition BackgroundTransition();
        void BackgroundTransition(Xaml::BrushTransition const& value);
        Xaml::BrushTransition backgroundTransition{ nullptr };
        virtual Media::Brush BorderBrushProtected();
        virtual void BorderBrushProtected(Media::Brush const& value);
        virtual Xaml::Thickness BorderThicknessProtected();
        virtual void BorderThicknessProtected(Xaml::Thickness const& value);
        virtual Controls::BackgroundSizing sizing();
        virtual Xaml::CornerRadius CornerRadiusProtected();
        virtual void CornerRadiusProtected(Xaml::CornerRadius const& value);
        mux::runtime::tracker_ref<Media::Brush> outline{ tracking };
        Xaml::Thickness thickness{};
        Xaml::CornerRadius radius{};
        void paint(Surface&, Rect const&, double) override;
        mux::runtime::tracker_ref<Controls::UIElementCollection> collection{ tracking };
    };
}
