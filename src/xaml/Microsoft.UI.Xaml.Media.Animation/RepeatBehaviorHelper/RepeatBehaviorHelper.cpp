// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.RepeatBehaviorHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    RepeatBehavior RepeatBehaviorHelper::Forever() { return { 0, {}, Kind::Forever }; }

    RepeatBehavior RepeatBehaviorHelper::FromCount(double count)
    {
            if (!std::isfinite(count) || count < 0) throw hresult_invalid_argument();
            return { count, {}, Kind::Count };
        }

    RepeatBehavior RepeatBehaviorHelper::FromDuration(Span const& duration)
    {
            if (duration.count() < 0) throw hresult_invalid_argument();
            return { 0, duration, Kind::Duration };
        }

    bool RepeatBehaviorHelper::GetHasCount(RepeatBehavior const& value) { return value.Type == Kind::Count; }

    bool RepeatBehaviorHelper::GetHasDuration(RepeatBehavior const& value) { return value.Type == Kind::Duration; }

    bool RepeatBehaviorHelper::Equals(RepeatBehavior const& a, RepeatBehavior const& b)
    {
            if (a.Type != b.Type) return false;
            if (GetHasDuration(a)) return a.Duration == b.Duration;
            if (GetHasCount(a)) return a.Count == b.Count;
            return a.Type == Kind::Forever;
        }
}
