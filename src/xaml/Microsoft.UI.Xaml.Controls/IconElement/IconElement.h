// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.IconElement.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct IconElement : generated::IconElementT<IconElement>
    {
        void set_child(Xaml::FrameworkElement const&);
        Controls::TextBlock glyph();
        Visuals children() override;
        mux::runtime::tracker_ref<Xaml::FrameworkElement> child{ tracking };

    };
}
