// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.ManipulationPivot.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationPivot : ManipulationPivotT<ManipulationPivot>
    {
        using Point = winrt::Windows::Foundation::Point;
        ManipulationPivot() = default;
        ManipulationPivot(Point const& value, double distance) : center(value), radius(distance) {}
        Point Center() { return center; }
        void Center(Point const& value) { center = value; }
        double Radius() { return radius; }
        void Radius(double value) { radius = value; }

    private:
        Point center{};
        double radius{};
    };
}
