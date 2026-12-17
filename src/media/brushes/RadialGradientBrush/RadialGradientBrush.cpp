// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.RadialGradientBrush.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    RadialGradientBrush::Stops RadialGradientBrush::GradientStops()
    {
            if (!stops.get()) stops.set(single_threaded_observable_vector<Media::GradientStop>());
            return stops.get();
        }
}
