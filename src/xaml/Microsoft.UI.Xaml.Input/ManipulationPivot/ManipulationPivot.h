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
        ManipulationPivot(Point const& value, double distance);
        Point Center();
        void Center(Point const& value);
        double Radius();
        void Radius(double value);

    private:
        Point center{};
        double radius{};
    };
}
