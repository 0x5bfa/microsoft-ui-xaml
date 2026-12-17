// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Shapes.Polygon.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    Polygon::Object Polygon::initial(Property const& key)
    {
            if (&key != &PointsDescriptor) return Shape::initial(key);
            if (!points.get()) points.set(Media::PointCollection());
            return points.get();
        }

    Polygon::Outline Polygon::outline(Size, Subscriptions& changes)
    {
            auto list = Points();
            changes.watch(list);
            return mux::runtime::geometry::polygon(list, true, FillRule());
        }
}
