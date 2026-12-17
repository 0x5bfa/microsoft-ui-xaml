// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "SizeHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    SizeHelper::Size SizeHelper::Empty() { return { -INFINITY, -INFINITY }; }

    SizeHelper::Size SizeHelper::FromDimensions(float width, float height)
    {
            if (width < 0 || height < 0) throw hresult_invalid_argument();
            return { width, height };
        }

    bool SizeHelper::GetIsEmpty(Size value) { return value.Width < 0 || value.Height < 0; }

    bool SizeHelper::Equals(Size a, Size b) { return GetIsEmpty(a) ? GetIsEmpty(b) : a == b; }
}
