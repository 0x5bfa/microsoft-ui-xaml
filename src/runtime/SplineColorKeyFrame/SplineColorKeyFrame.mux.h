// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.SplineColorKeyFrame.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct SplineColorKeyFrame : generated::SplineColorKeyFrameT<SplineColorKeyFrame>
    {
        SplineColorKeyFrame() { initialize(KeySplineDescriptor, Animation::KeySpline()); }
    };
}
