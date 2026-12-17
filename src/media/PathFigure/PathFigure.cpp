// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.PathFigure.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    bool PathFigure::DefaultIsFilled() { return true; }

    PathFigure::Object PathFigure::initial(Property const& key)
    {
            if (&key != &SegmentsDescriptor) return DependencyObject::initial(key);
            if (!list.get()) list.set(Media::PathSegmentCollection());
            return list.get();
        }
}
