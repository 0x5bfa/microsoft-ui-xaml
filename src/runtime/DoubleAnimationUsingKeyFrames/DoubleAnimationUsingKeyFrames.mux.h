// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.DoubleAnimationUsingKeyFrames.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct DoubleAnimationUsingKeyFrames : generated::DoubleAnimationUsingKeyFramesT<DoubleAnimationUsingKeyFrames>
    {
        Animation::DoubleKeyFrameCollection KeyFrames()
        {
            if (!frames.get()) frames.set(Animation::DoubleKeyFrameCollection());
            return frames.get();
        }
        double natural() override;
        Object sample(double seconds, double, Object const& base) override;
    private:
        mux::runtime::tracker_ref<Animation::DoubleKeyFrameCollection> frames{ tracking };
    };
}
