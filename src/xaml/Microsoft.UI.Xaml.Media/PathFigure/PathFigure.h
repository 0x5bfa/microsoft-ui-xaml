// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PathFigure.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PathFigure : generated::PathFigureT<PathFigure>
    {
        static bool DefaultIsFilled();
        Object initial(Property const& key) override;

        mux::runtime::tracker_ref<Media::PathSegmentCollection> list{ tracking };
    };
}
