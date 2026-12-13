// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.Timeline.mux.g.h"
#include <atomic>

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct Timeline : generated::TimelineT<Timeline>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        static Span DefaultBeginTime() { return {}; }
        static double DefaultSpeedRatio() { return 1; }
        static Animation::RepeatBehavior DefaultRepeatBehavior() { return { 1, {}, RepeatBehaviorType::Count }; }
        static bool AllowDependentAnimations() { return dependent.load(); }
        static void AllowDependentAnimations(bool value) { dependent.store(value); }
        virtual double natural() { return 1; }
        virtual Object sample(double, double, Object const& base) { return base; }
        void complete()
        {
            raise<winrt::Windows::Foundation::EventHandler<Object>>(
                L"Microsoft.UI.Xaml.Media.Animation.Timeline.Completed",
                get_strong().as<Animation::Timeline>(), Object{ nullptr });
        }
        weak_ref<Xaml::DependencyObject> target;
        hstring targetName, targetPath;
    private:
        inline static std::atomic<bool> dependent{ true };
    };
}
