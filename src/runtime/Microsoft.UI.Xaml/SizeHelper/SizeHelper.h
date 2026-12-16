// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "SizeHelper.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SizeHelper : SizeHelperT<SizeHelper>
    {
        using Size = winrt::Windows::Foundation::Size;
        static Size Empty() { return { -INFINITY, -INFINITY }; }
        static Size FromDimensions(float width, float height)
        {
            if (width < 0 || height < 0) throw hresult_invalid_argument();
            return { width, height };
        }
        static bool GetIsEmpty(Size value) { return value.Width < 0 || value.Height < 0; }
        static bool Equals(Size a, Size b) { return GetIsEmpty(a) ? GetIsEmpty(b) : a == b; }
    };
}
