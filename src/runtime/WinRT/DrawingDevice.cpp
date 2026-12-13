// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "Host.h"
#include <d3d11.h>
#include <d2d1_1.h>

namespace mux::runtime
{
    using namespace winrt;

    // Only the Direct2D device is shared. Each draw has its own context, target and readback.
    struct DrawingDevice
    {
        com_ptr<ID2D1Device> device;

        DrawingDevice()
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

        void draw(Surface& frame)
        {
            com_ptr<ID2D1DeviceContext> context;
            check_hresult(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, context.put()));
            auto size = D2D1::SizeU(frame.width, frame.height);
            auto format = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
            auto bitmap = [&](D2D1_BITMAP_OPTIONS flags)
            {
                com_ptr<ID2D1Bitmap1> value;
                auto properties = D2D1::BitmapProperties1(flags, format);
                check_hresult(context->CreateBitmap(size, nullptr, 0, &properties, value.put()));
                return value;
            };
            auto target = bitmap(D2D1_BITMAP_OPTIONS_TARGET);
            context->SetTarget(target.get());
            context->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
            com_ptr<ID2D1SolidColorBrush> brush;
            check_hresult(context->CreateSolidColorBrush(D2D1::ColorF(0u), brush.put()));
            context->BeginDraw();
            context->Clear();
            for (auto const& fill : frame.fills)
            {
                auto c = fill.color;
                auto r = fill.bounds;
                brush->SetColor(D2D1::ColorF(c.R / 255.f, c.G / 255.f, c.B / 255.f, c.A / 255.f));
                auto x = [&](float value) { return float(std::round((value - frame.originX) * frame.scale)); };
                auto y = [&](float value) { return float(std::round((value - frame.originY) * frame.scaleY)); };
                context->FillRectangle(D2D1::RectF(x(r.X), y(r.Y), x(r.X + r.Width), y(r.Y + r.Height)), brush.get());
            }
            check_hresult(context->EndDraw());
            auto copy = bitmap(D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW);
            check_hresult(copy->CopyFromBitmap(nullptr, target.get(), nullptr));
            D2D1_MAPPED_RECT mapped{};
            check_hresult(copy->Map(D2D1_MAP_OPTIONS_READ, &mapped));
            for (int y = 0; y < frame.height; ++y)
            {
                std::memcpy(frame.pixels.data() + size_t(y) * frame.width,
                    mapped.bits + size_t(y) * mapped.pitch, size_t(frame.width) * sizeof(uint32_t));
            }
            check_hresult(copy->Unmap());
        }
    };

    static thread_local std::weak_ptr<DrawingDevice> sharedDevice;

    void Surface::discard_device()
    {
        if (device) device->device = nullptr;
        device.reset();
    }

    void Surface::rasterize()
    {
        pixels.resize(size_t(width) * height);
        if (pixels.empty()) return;
        for (int attempt = 0; ; ++attempt)
        {
            if (!device || !device->device) device = sharedDevice.lock();
            if (!device || !device->device)
            {
                device = std::make_shared<DrawingDevice>();
                sharedDevice = device;
            }
            try
            {
                device->draw(*this);
                return;
            }
            catch (hresult_error const& error)
            {
                auto code = error.code();
                if (code != D2DERR_RECREATE_TARGET && code != DXGI_ERROR_DEVICE_REMOVED &&
                    code != DXGI_ERROR_DEVICE_RESET && code != DXGI_ERROR_DEVICE_HUNG) throw;
                discard_device();
                // Replay the commands once without reentering layout, binding or event handlers.
                if (attempt) throw;
            }
        }
    }
}
