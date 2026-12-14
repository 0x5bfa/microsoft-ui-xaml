// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Border.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Border : generated::BorderT<Border>
    {
        Visual Child() { return child.get(); }
        void Child(Visual const&);
        Visuals children() override { return Child() ? Visuals{ Child() } : Visuals{}; }
        Xaml::Thickness inset() override;
        Xaml::BrushTransition BackgroundTransition() { return backgroundTransition; }
        void BackgroundTransition(Xaml::BrushTransition const& value) { backgroundTransition = value; }
        Xaml::BrushTransition backgroundTransition{ nullptr };
        void paint(Surface&, Rect const&, double) override;
        mux::runtime::tracker_ref<Visual> child{ tracking };
    };
}
