// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.RadialGradientBrush.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct RadialGradientBrush : generated::RadialGradientBrushT<RadialGradientBrush>
    {
        using Stops = winrt::Windows::Foundation::Collections::IObservableVector<Media::GradientStop>;
        Stops GradientStops()
        {
            if (!stops.get()) stops.set(single_threaded_observable_vector<Media::GradientStop>());
            return stops.get();
        }

        mux::runtime::tracker_ref<Stops> stops{ tracking };
    };
}
