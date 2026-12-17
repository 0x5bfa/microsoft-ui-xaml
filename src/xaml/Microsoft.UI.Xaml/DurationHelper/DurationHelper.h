// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DurationHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DurationHelper : DurationHelperT<DurationHelper>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        static Xaml::Duration Automatic() { return {}; }
        static Xaml::Duration Forever() { return { {}, DurationType::Forever }; }
        static Xaml::Duration FromTimeSpan(Span const& value)
        {
            if (value.count() < 0) throw hresult_invalid_argument();
            return { value, DurationType::TimeSpan };
        }
        static bool GetHasTimeSpan(Xaml::Duration const& value) { return value.Type == DurationType::TimeSpan; }
        static int32_t Compare(Xaml::Duration const& a, Xaml::Duration const& b)
        {
            if (a.Type != b.Type) return a.Type < b.Type ? -1 : 1;
            if (!GetHasTimeSpan(a)) return 0;
            return int32_t(a.TimeSpan > b.TimeSpan) - int32_t(a.TimeSpan < b.TimeSpan);
        }
        static bool Equals(Xaml::Duration const& a, Xaml::Duration const& b) { return Compare(a, b) == 0; }
        static Xaml::Duration Add(Xaml::Duration const& a, Xaml::Duration const& b)
        {
            if (a.Type == DurationType::Automatic || b.Type == DurationType::Automatic) return Automatic();
            if (!GetHasTimeSpan(a) || !GetHasTimeSpan(b)) return Forever();
            auto ticks = uint64_t(a.TimeSpan.count()) + uint64_t(b.TimeSpan.count());
            return { Span(int64_t(ticks)), DurationType::TimeSpan };
        }
        static Xaml::Duration Subtract(Xaml::Duration const& a, Xaml::Duration const& b)
        {
            if (!GetHasTimeSpan(b) || a.Type == DurationType::Automatic) return Automatic();
            if (!GetHasTimeSpan(a)) return Forever();
            auto ticks = uint64_t(a.TimeSpan.count()) - uint64_t(b.TimeSpan.count());
            return { Span(int64_t(ticks)), DurationType::TimeSpan };
        }
    };
}
