// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Polyline.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Polyline : generated::PolylineT<Polyline>
    {
        Object initial(Property const& key) override
        {
            if (&key != &PointsDescriptor) return Shape::initial(key);
            if (!points.get()) points.set(Media::PointCollection());
            return points.get();
        }

        Outline outline(Size, Subscriptions& changes) override
        {
            auto list = Points();
            changes.watch(list);
            return mux::runtime::geometry::polygon(list, false, FillRule());
        }

        mux::runtime::tracker_ref<Media::PointCollection> points{ tracking };
    };
}
