// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.MapElementClickEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    MapElementClickEventArgs::MapElementClickEventArgs(Point const& point, Controls::MapElement const& item) : location(point)
        {
            element.set(item);
        }

    MapElementClickEventArgs::Point MapElementClickEventArgs::Location() const { return location; }

    Controls::MapElement MapElementClickEventArgs::Element() const { return element.get(); }
}
