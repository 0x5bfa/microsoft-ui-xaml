// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Polyline.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Polyline : generated::PolylineT<Polyline>
    {
        Object initial(Property const& key) override;

        Outline outline(Size, Subscriptions& changes) override;

        mux::runtime::tracker_ref<Media::PointCollection> points{ tracking };
    };
}
