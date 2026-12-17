// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PathGeometry.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PathGeometry : generated::PathGeometryT<PathGeometry>
    {
        Object initial(Property const& key) override
        {
            if (&key != &FiguresDescriptor) return Geometry::initial(key);
            if (!list.get()) list.set(Media::PathFigureCollection());
            return list.get();
        }

        mux::runtime::tracker_ref<Media::PathFigureCollection> list{ tracking };
    };
}
