// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ColorDisplayNameHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    hstring ColorDisplayNameHelper::ToDisplayName(winrt::Windows::UI::Color const& color)
    {
            return winrt::Windows::UI::ColorHelper::ToDisplayName(color);
        }
}
