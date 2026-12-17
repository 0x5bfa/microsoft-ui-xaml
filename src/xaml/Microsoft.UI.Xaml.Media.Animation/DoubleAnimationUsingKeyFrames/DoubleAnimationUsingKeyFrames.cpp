// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERPOLATION)
    double DoubleAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object DoubleAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscreteDoubleKeyFrame, Animation::EasingDoubleKeyFrame,
            Animation::SplineDoubleKeyFrame>(KeyFrames(), seconds, base);
    }
#else
#include "Media.Animation.DoubleAnimationUsingKeyFrames.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Animation::DoubleKeyFrameCollection DoubleAnimationUsingKeyFrames::KeyFrames()
    {
            if (!frames.get()) frames.set(Animation::DoubleKeyFrameCollection());
            return frames.get();
        }
}
#endif
