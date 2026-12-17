// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERPOLATION)
    double ColorAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object ColorAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscreteColorKeyFrame, Animation::EasingColorKeyFrame,
            Animation::SplineColorKeyFrame>(KeyFrames(), seconds, base);
    }
#else
#include "Media.Animation.ColorAnimationUsingKeyFrames.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Animation::ColorKeyFrameCollection ColorAnimationUsingKeyFrames::KeyFrames()
    {
            if (!frames.get()) frames.set(Animation::ColorKeyFrameCollection());
            return frames.get();
        }
}
#endif
