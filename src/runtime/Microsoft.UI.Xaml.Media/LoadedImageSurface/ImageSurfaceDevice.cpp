// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/LoadedImageSurface/LoadedImageSurface.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.mux.h"
#include <d3d11.h>
#include <d2d1_1.h>
#include <windows.graphics.interop.h>
#include <winrt/Microsoft.Graphics.DirectX.h>
#include <winrt/Microsoft.UI.Composition.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    // Share the rendering device across images on a compositor, but keep a
    // stable, independently resizable surface for every facade.
    struct LoadedImageSurface::Device
    {
        com_ptr<ID3D11Device> direct3d;
        UI::Composition::CompositionGraphicsDevice graphics{ nullptr };

        void ensure(UI::Composition::Compositor const& compositor)
        {
            if (graphics && direct3d && SUCCEEDED(direct3d->GetDeviceRemovedReason())) return;
            auto create = [](D3D_DRIVER_TYPE driver, com_ptr<ID3D11Device>& device)
            {
                return D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                    nullptr, 0, D3D11_SDK_VERSION, device.put(), nullptr, nullptr);
            };
            com_ptr<ID3D11Device> replacement;
            if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE, replacement)))
                check_hresult(create(D3D_DRIVER_TYPE_WARP, replacement));
            com_ptr<ID2D1Device> device;
            check_hresult(D2D1CreateDevice(replacement.as<IDXGIDevice>().get(), nullptr, device.put()));
            if (graphics)
            {
                check_hresult(graphics.as<UI::Composition::ICompositionGraphicsDeviceInterop>()->SetRenderingDevice(device.get()));
            }
            else
            {
                UI::Composition::ICompositionGraphicsDevice value{ nullptr };
                check_hresult(compositor.as<UI::Composition::ICompositorInterop>()->CreateGraphicsDevice(device.get(), &value));
                graphics = value.as<UI::Composition::CompositionGraphicsDevice>();
            }
            direct3d = std::move(replacement);
        }
    };

    void LoadedImageSurface::create_surface()
    {
        using namespace winrt::Microsoft::Graphics::DirectX;
        auto compositor = CompositionTarget::GetCompositorForCurrentThread();
        static thread_local std::weak_ptr<Device> shared;
        device = shared.lock();
        if (!device || device->graphics.Compositor() != compositor)
        {
            device = std::make_shared<Device>();
            device->ensure(compositor);
            shared = device;
        }
        else device->ensure(compositor);

        // Composition can ask for the real surface before any bytes arrive.
        // Unknown or large dimensions need a virtual surface from the start.
        constexpr auto format = DirectXPixelFormat::B8G8R8A8UIntNormalized;
        constexpr auto alpha = DirectXAlphaMode::Premultiplied;
        if (maximum.Width > 0 && maximum.Height > 0 && std::max(maximum.Width, maximum.Height) <= 512)
            surface = device->graphics.CreateDrawingSurface2({ 0, 0 }, format, alpha);
        else
            surface = device->graphics.CreateVirtualDrawingSurface({ 0, 0 }, format, alpha)
                .as<UI::Composition::CompositionDrawingSurface>();
    }

    LoadedImageSurface::CompositionSurface LoadedImageSurface::GetRealSurface()
    {
        check_open();
        return surface.as<CompositionSurface>();
    }

    void LoadedImageSurface::draw(ImageData const& image)
    {
        device->ensure(device->graphics.Compositor());
        surface.Resize({ int32_t(image.width), int32_t(image.height) });
        auto target = surface.as<UI::Composition::ICompositionDrawingSurfaceInterop>();
        auto stride = image.width * 4;
        // Limit intermediate bitmaps to a tile even on a lower feature-level
        // device. BeginDraw's offset is relative to the origin of this tile.
        constexpr uint32_t tile = 2048;
        for (uint32_t y = 0; y < image.height; y += tile)
            for (uint32_t x = 0; x < image.width; x += tile)
            {
                uint32_t width = std::min(tile, image.width - x);
                uint32_t height = std::min(tile, image.height - y);
                RECT update{ LONG(x), LONG(y), LONG(x + width), LONG(y + height) };
                com_ptr<ID2D1DeviceContext> context;
                POINT offset{};
                check_hresult(target->BeginDraw(&update, __uuidof(ID2D1DeviceContext), context.put_void(), &offset));
                try
                {
                    ID2D1RenderTarget* canvas = context.get();
                    canvas->SetDpi(96, 96);
                    canvas->SetTransform(D2D1::Matrix3x2F::Translation(float(offset.x), float(offset.y)));
                    auto properties = D2D1::BitmapProperties(D2D1::PixelFormat(
                        DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
                    com_ptr<ID2D1Bitmap> pixels;
                    check_hresult(canvas->CreateBitmap(D2D1::SizeU(width, height),
                        image.pixels.data() + y * stride + x * 4, stride, properties, pixels.put()));
                    canvas->Clear();
                    canvas->DrawBitmap(pixels.get());
                }
                catch (...)
                {
                    target->EndDraw();
                    throw;
                }
                check_hresult(target->EndDraw());
            }
    }
}
