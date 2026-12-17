// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <d2d1_1.h>
#include <winrt/base.h>

#include <memory>

namespace mux::runtime
{
    struct DrawingDevice
    {
        DrawingDevice();

        static std::shared_ptr<DrawingDevice> get();

        winrt::com_ptr<ID2D1Device> device;
    };
}
