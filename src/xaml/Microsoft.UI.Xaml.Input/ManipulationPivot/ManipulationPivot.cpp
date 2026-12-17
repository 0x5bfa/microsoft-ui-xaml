// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ManipulationPivot.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    ManipulationPivot::ManipulationPivot(Point const& value, double distance) : center(value), radius(distance) {}

    ManipulationPivot::Point ManipulationPivot::Center() { return center; }

    void ManipulationPivot::Center(Point const& value) { center = value; }

    double ManipulationPivot::Radius() { return radius; }

    void ManipulationPivot::Radius(double value) { radius = value; }
}
