// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.PolyQuadraticBezierSegment.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    PolyQuadraticBezierSegment::Object PolyQuadraticBezierSegment::initial(Property const& key)
    {
            if (&key != &PointsDescriptor) return PathSegment::initial(key);
            if (!list.get()) list.set(Media::PointCollection());
            return list.get();
        }
}
