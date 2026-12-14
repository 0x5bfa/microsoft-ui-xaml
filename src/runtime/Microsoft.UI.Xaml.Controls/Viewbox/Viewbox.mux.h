// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Viewbox.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Viewbox : generated::ViewboxT<Viewbox>
    {
        static Media::Stretch DefaultStretch() { return Media::Stretch::Uniform; }
        static Controls::StretchDirection DefaultStretchDirection() { return Controls::StretchDirection::Both; }

        Visual Child();
        void Child(Visual const&);
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;

    private:
        Controls::Border container();
        Size scale_factor(Size, Size);
        mux::runtime::tracker_ref<Controls::Border> hostBorder{ tracking };
    };
}
