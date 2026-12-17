// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERPOLATION)
    double PointAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object PointAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscretePointKeyFrame, Animation::EasingPointKeyFrame,
            Animation::SplinePointKeyFrame>(KeyFrames(), seconds, base);
    }
#else
#include "Media.Animation.PointAnimationUsingKeyFrames.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Animation::PointKeyFrameCollection PointAnimationUsingKeyFrames::KeyFrames()
    {
            if (!frames.get()) frames.set(Animation::PointKeyFrameCollection());
            return frames.get();
        }
}
#endif
