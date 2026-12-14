// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.RepeatBehaviorHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct RepeatBehaviorHelper : RepeatBehaviorHelperT<RepeatBehaviorHelper>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        using Kind = Animation::RepeatBehaviorType;
        static RepeatBehavior Forever() { return { 0, {}, Kind::Forever }; }
        static RepeatBehavior FromCount(double count)
        {
            if (!std::isfinite(count) || count < 0) throw hresult_invalid_argument();
            return { count, {}, Kind::Count };
        }
        static RepeatBehavior FromDuration(Span const& duration)
        {
            if (duration.count() < 0) throw hresult_invalid_argument();
            return { 0, duration, Kind::Duration };
        }
        static bool GetHasCount(RepeatBehavior const& value) { return value.Type == Kind::Count; }
        static bool GetHasDuration(RepeatBehavior const& value) { return value.Type == Kind::Duration; }
        static bool Equals(RepeatBehavior const& a, RepeatBehavior const& b)
        {
            if (a.Type != b.Type) return false;
            if (GetHasDuration(a)) return a.Duration == b.Duration;
            if (GetHasCount(a)) return a.Count == b.Count;
            return a.Type == Kind::Forever;
        }
    };
}
