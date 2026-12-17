// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.PathGeometry.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    PathGeometry::Object PathGeometry::initial(Property const& key)
    {
            if (&key != &FiguresDescriptor) return Geometry::initial(key);
            if (!list.get()) list.set(Media::PathFigureCollection());
            return list.get();
        }
}
