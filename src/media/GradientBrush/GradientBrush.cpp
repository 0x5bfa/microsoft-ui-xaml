// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.GradientBrush.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    Media::BrushMappingMode GradientBrush::DefaultMappingMode() { return Media::BrushMappingMode::RelativeToBoundingBox; }

    Media::ColorInterpolationMode GradientBrush::DefaultColorInterpolationMode() { return Media::ColorInterpolationMode::SRgbLinearInterpolation; }

    GradientBrush::Object GradientBrush::initial(Property const& key)
    {
            if (&key != &GradientStopsDescriptor) return Brush::initial(key);
            if (!stops.get()) stops.set(Media::GradientStopCollection());
            return stops.get();
        }
}
