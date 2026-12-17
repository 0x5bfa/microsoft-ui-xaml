// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.SplineColorKeyFrame.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    SplineColorKeyFrame::SplineColorKeyFrame() { initialize(KeySplineDescriptor, Animation::KeySpline()); }
}
