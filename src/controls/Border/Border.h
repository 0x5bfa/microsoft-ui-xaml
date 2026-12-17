// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Border.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Border : generated::BorderT<Border>
    {
        Visual Child();
        void Child(Visual const&);
        Visuals children() override;
        Xaml::Thickness inset() override;
        Xaml::BrushTransition BackgroundTransition();
        void BackgroundTransition(Xaml::BrushTransition const& value);
        Xaml::BrushTransition backgroundTransition{ nullptr };
        void paint(Surface&, Rect const&, double) override;
        mux::runtime::tracker_ref<Visual> child{ tracking };
    };
}
