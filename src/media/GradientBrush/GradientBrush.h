// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.GradientBrush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct GradientBrush : generated::GradientBrushT<GradientBrush>
    {
        static Media::BrushMappingMode DefaultMappingMode();
        static Media::ColorInterpolationMode DefaultColorInterpolationMode();
        Object initial(Property const& key) override;
        mux::runtime::tracker_ref<Media::GradientStopCollection> stops{ tracking };
    };
}
