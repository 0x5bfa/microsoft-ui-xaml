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
        static RepeatBehavior Forever();
        static RepeatBehavior FromCount(double count);
        static RepeatBehavior FromDuration(Span const& duration);
        static bool GetHasCount(RepeatBehavior const& value);
        static bool GetHasDuration(RepeatBehavior const& value);
        static bool Equals(RepeatBehavior const& a, RepeatBehavior const& b);
    };
}
