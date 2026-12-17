// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.SplineDoubleKeyFrame.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    SplineDoubleKeyFrame::SplineDoubleKeyFrame() { initialize(KeySplineDescriptor, Animation::KeySpline()); }
}
