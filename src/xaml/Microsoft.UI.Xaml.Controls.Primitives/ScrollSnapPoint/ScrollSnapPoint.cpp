// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ScrollSnapPoint.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollSnapPoint::ScrollSnapPoint(double position, ScrollSnapPointsAlignment origin) : value(position)
        { alignment = origin; }

    double ScrollSnapPoint::Value() { return value; }
}
