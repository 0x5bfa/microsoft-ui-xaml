// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.Timeline.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Timeline::Span Timeline::DefaultBeginTime() { return {}; }

    double Timeline::DefaultSpeedRatio() { return 1; }

    Animation::RepeatBehavior Timeline::DefaultRepeatBehavior() { return { 1, {}, RepeatBehaviorType::Count }; }

    bool Timeline::AllowDependentAnimations() { return dependent.load(); }

    void Timeline::AllowDependentAnimations(bool value) { dependent.store(value); }

    double Timeline::natural() { return 1; }

    Timeline::Object Timeline::sample(double, double, Object const& base) { return base; }

    void Timeline::complete()
    {
            raise<winrt::Windows::Foundation::EventHandler<Object>>(
                L"Microsoft.UI.Xaml.Media.Animation.Timeline.Completed",
                get_strong().as<Animation::Timeline>(), Object{ nullptr });
        }
}
