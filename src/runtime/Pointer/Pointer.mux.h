// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.Pointer.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct Pointer : PointerT<Pointer>
    {
        using Device = UI::Input::PointerDeviceType;
        explicit Pointer(UI::Input::PointerPoint const& point) :
            id(point.PointerId()), device(point.PointerDeviceType()), down(point.IsInContact()),
            inRange(point.Properties().IsInRange()) {}
        uint32_t PointerId() { return id; }
        Device PointerDeviceType() { return device; }
        bool IsInContact() { return down; }
        bool IsInRange() { return inRange; }
        uint32_t id;
        Device device;
        bool down, inRange;
    };
}
