// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DurationHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::Duration DurationHelper::Automatic() { return {}; }

    Xaml::Duration DurationHelper::Forever() { return { {}, DurationType::Forever }; }

    Xaml::Duration DurationHelper::FromTimeSpan(Span const& value)
    {
            if (value.count() < 0) throw hresult_invalid_argument();
            return { value, DurationType::TimeSpan };
        }

    bool DurationHelper::GetHasTimeSpan(Xaml::Duration const& value) { return value.Type == DurationType::TimeSpan; }

    int32_t DurationHelper::Compare(Xaml::Duration const& a, Xaml::Duration const& b)
    {
            if (a.Type != b.Type) return a.Type < b.Type ? -1 : 1;
            if (!GetHasTimeSpan(a)) return 0;
            return int32_t(a.TimeSpan > b.TimeSpan) - int32_t(a.TimeSpan < b.TimeSpan);
        }

    bool DurationHelper::Equals(Xaml::Duration const& a, Xaml::Duration const& b) { return Compare(a, b) == 0; }

    Xaml::Duration DurationHelper::Add(Xaml::Duration const& a, Xaml::Duration const& b)
    {
            if (a.Type == DurationType::Automatic || b.Type == DurationType::Automatic) return Automatic();
            if (!GetHasTimeSpan(a) || !GetHasTimeSpan(b)) return Forever();
            auto ticks = uint64_t(a.TimeSpan.count()) + uint64_t(b.TimeSpan.count());
            return { Span(int64_t(ticks)), DurationType::TimeSpan };
        }

    Xaml::Duration DurationHelper::Subtract(Xaml::Duration const& a, Xaml::Duration const& b)
    {
            if (!GetHasTimeSpan(b) || a.Type == DurationType::Automatic) return Automatic();
            if (!GetHasTimeSpan(a)) return Forever();
            auto ticks = uint64_t(a.TimeSpan.count()) - uint64_t(b.TimeSpan.count());
            return { Span(int64_t(ticks)), DurationType::TimeSpan };
        }
}
