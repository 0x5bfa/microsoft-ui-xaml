// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Polygon.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Polygon : generated::PolygonT<Polygon>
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
            return mux::runtime::geometry::polygon(list, true, FillRule());
        }

        mux::runtime::tracker_ref<Media::PointCollection> points{ tracking };
    };
}
