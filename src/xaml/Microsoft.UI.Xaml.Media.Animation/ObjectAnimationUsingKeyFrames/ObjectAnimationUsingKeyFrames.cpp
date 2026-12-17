// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INTERPOLATION)
    double ObjectAnimationUsingKeyFrames::natural() { return last_time(KeyFrames()); }

    Timeline::Object ObjectAnimationUsingKeyFrames::sample(double seconds, double, Object const& base)
    {
        return key_value<Animation::DiscreteObjectKeyFrame, void, void>(KeyFrames(), seconds, base);
    }
#else
#include "Media.Animation.ObjectAnimationUsingKeyFrames.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Animation::ObjectKeyFrameCollection ObjectAnimationUsingKeyFrames::KeyFrames()
    {
            if (!frames.get()) frames.set(Animation::ObjectKeyFrameCollection());
            return frames.get();
        }
}
#endif
