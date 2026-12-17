// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/LoadedImageSurface/LoadedImageSurface.h"
#include "xaml/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.h"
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

#define WINUI_XAML_FROM_IMAGESURFACEDEVICE
#include "xaml/Microsoft.UI.Xaml.Media/LoadedImageSurface/LoadedImageSurface.cpp"
#undef WINUI_XAML_FROM_IMAGESURFACEDEVICE
}
