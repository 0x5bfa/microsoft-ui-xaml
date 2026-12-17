// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.GradientBrush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct GradientBrush : generated::GradientBrushT<GradientBrush>
    {
        static Media::BrushMappingMode DefaultMappingMode() { return Media::BrushMappingMode::RelativeToBoundingBox; }
        static Media::ColorInterpolationMode DefaultColorInterpolationMode() { return Media::ColorInterpolationMode::SRgbLinearInterpolation; }
        Object initial(Property const& key) override
        {
            if (&key != &GradientStopsDescriptor) return Brush::initial(key);
            if (!stops.get()) stops.set(Media::GradientStopCollection());
            return stops.get();
        }
        mux::runtime::tracker_ref<Media::GradientStopCollection> stops{ tracking };
    };
}
