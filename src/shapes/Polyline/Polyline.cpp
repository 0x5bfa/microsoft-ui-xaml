// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Shapes.Polyline.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    Polyline::Object Polyline::initial(Property const& key)
    {
            if (&key != &PointsDescriptor) return Shape::initial(key);
            if (!points.get()) points.set(Media::PointCollection());
            return points.get();
        }

    Polyline::Outline Polyline::outline(Size, Subscriptions& changes)
    {
            auto list = Points();
            changes.watch(list);
            return mux::runtime::geometry::polygon(list, false, FillRule());
        }
}
