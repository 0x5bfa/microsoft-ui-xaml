// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ThicknessHelper.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::Thickness ThicknessHelper::FromLengths(double l, double t, double r, double b) { return { l, t, r, b }; }

    Xaml::Thickness ThicknessHelper::FromUniformLength(double value) { return { value, value, value, value }; }
}
