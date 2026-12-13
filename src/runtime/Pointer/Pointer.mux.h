// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.Pointer.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct Pointer : PointerT<Pointer>
    {
        uint32_t PointerId() { return 1; }
        UI::Input::PointerDeviceType PointerDeviceType() { return UI::Input::PointerDeviceType::Mouse; }
        bool IsInContact() { return down; }
        bool IsInRange() { return true; }
        bool down{};
    };
}
