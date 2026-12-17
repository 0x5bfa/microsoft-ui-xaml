// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DurationHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DurationHelper : DurationHelperT<DurationHelper>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        static Xaml::Duration Automatic();
        static Xaml::Duration Forever();
        static Xaml::Duration FromTimeSpan(Span const& value);
        static bool GetHasTimeSpan(Xaml::Duration const& value);
        static int32_t Compare(Xaml::Duration const& a, Xaml::Duration const& b);
        static bool Equals(Xaml::Duration const& a, Xaml::Duration const& b);
        static Xaml::Duration Add(Xaml::Duration const& a, Xaml::Duration const& b);
        static Xaml::Duration Subtract(Xaml::Duration const& a, Xaml::Duration const& b);
    };
}
