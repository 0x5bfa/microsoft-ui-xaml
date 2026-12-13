// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.KeyTimeHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct KeyTimeHelper : KeyTimeHelperT<KeyTimeHelper>
    {
        static Animation::KeyTime FromTimeSpan(winrt::Windows::Foundation::TimeSpan const& value)
        {
            if (value.count() < 0) throw hresult_invalid_argument();
            return { value };
        }
    };
}
