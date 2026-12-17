// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "SizeHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SizeHelper : SizeHelperT<SizeHelper>
    {
        using Size = winrt::Windows::Foundation::Size;
        static Size Empty();
        static Size FromDimensions(float width, float height);
        static bool GetIsEmpty(Size value);
        static bool Equals(Size a, Size b);
    };
}
