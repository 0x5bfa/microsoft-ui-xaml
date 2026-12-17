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
        static Span DefaultBeginTime();
        static double DefaultSpeedRatio();
        static Animation::RepeatBehavior DefaultRepeatBehavior();
        static bool AllowDependentAnimations();
        static void AllowDependentAnimations(bool value);
        virtual double natural();
        virtual Object sample(double, double, Object const& base);
        void complete();
        weak_ref<Xaml::DependencyObject> target;
    private:
        inline static std::atomic<bool> dependent{ true };
    };
}
