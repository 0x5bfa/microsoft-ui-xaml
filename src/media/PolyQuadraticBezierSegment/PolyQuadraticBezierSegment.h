// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PolyQuadraticBezierSegment.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PolyQuadraticBezierSegment : generated::PolyQuadraticBezierSegmentT<PolyQuadraticBezierSegment>
    {
        Object initial(Property const& key) override;

        mux::runtime::tracker_ref<Media::PointCollection> list{ tracking };
    };
}
