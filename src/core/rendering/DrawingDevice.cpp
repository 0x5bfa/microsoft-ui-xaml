// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DrawingDevice.h"

#include <d3d11.h>

namespace mux::runtime
{
    using namespace winrt;

    DrawingDevice::DrawingDevice()
    {
        com_ptr<ID3D11Device> d3d;
        auto create = [&](D3D_DRIVER_TYPE driver)
        {
            return D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                nullptr, 0, D3D11_SDK_VERSION, d3d.put(), nullptr, nullptr);
        };
        if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE))) check_hresult(create(D3D_DRIVER_TYPE_WARP));
        auto dxgi = d3d.as<IDXGIDevice>();
        check_hresult(D2D1CreateDevice(dxgi.get(), nullptr, device.put()));
    }

    std::shared_ptr<DrawingDevice> DrawingDevice::get()
    {
        static thread_local std::weak_ptr<DrawingDevice> sharedDevice;
        auto device = sharedDevice.lock();
        if (!device || !device->device)
        {
            device = std::make_shared<DrawingDevice>();
            sharedDevice = device;
        }
        return device;
    }
}
