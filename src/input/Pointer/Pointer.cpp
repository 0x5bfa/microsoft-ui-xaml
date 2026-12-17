// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.Pointer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    Pointer::Pointer(UI::Input::PointerPoint const& point) :
            id(point.PointerId()), device(point.PointerDeviceType()), down(point.IsInContact()),
            inRange(point.Properties().IsInRange()) {}

    uint32_t Pointer::PointerId() { return id; }

    Pointer::Device Pointer::PointerDeviceType() { return device; }

    bool Pointer::IsInContact() { return down; }

    bool Pointer::IsInRange() { return inRange; }
}
