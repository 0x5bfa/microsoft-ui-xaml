// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ZoomSnapPoint.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ZoomSnapPoint::ZoomSnapPoint(double position) : value(position)
        {}

    double ZoomSnapPoint::Value() { return value; }
}
