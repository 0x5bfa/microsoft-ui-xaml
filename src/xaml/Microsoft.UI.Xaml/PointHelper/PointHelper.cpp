// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "PointHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    winrt::Windows::Foundation::Point PointHelper::FromCoordinates(float x, float y) { return { x, y }; }
}
