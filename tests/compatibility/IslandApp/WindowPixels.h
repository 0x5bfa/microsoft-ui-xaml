// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <d3d11.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>

namespace test
{
    namespace capture = winrt::Windows::Graphics::Capture;
    namespace dx = winrt::Windows::Graphics::DirectX;

    // Read the composed result of the test's own borderless HWND. Never use
    // desktop coordinates or a monitor capture. No images are persisted.
    class WindowPixels
    {
    public:
        explicit WindowPixels(HWND window)
        {
            using namespace winrt;
            if (!window || GetWindowThreadProcessId(window, nullptr) != GetCurrentThreadId())
                throw hresult_invalid_argument();
            auto interop = get_activation_factory<capture::GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
            capture::GraphicsCaptureItem item{ nullptr };
            check_hresult(interop->CreateForWindow(window, guid_of<capture::GraphicsCaptureItem>(), put_abi(item)));
            auto create = [&](D3D_DRIVER_TYPE driver)
            {
                return D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                    D3D11_SDK_VERSION, device.put(), nullptr, context.put());
            };
            auto result = create(D3D_DRIVER_TYPE_HARDWARE);
            check_hresult(result == DXGI_ERROR_UNSUPPORTED ? create(D3D_DRIVER_TYPE_WARP) : result);
            com_ptr<::IInspectable> graphics;
            check_hresult(CreateDirect3D11DeviceFromDXGIDevice(device.as<IDXGIDevice>().get(), graphics.put()));
            pool = capture::Direct3D11CaptureFramePool::CreateFreeThreaded(
                graphics.as<dx::Direct3D11::IDirect3DDevice>(), dx::DirectXPixelFormat::B8G8R8A8UIntNormalized, 2, item.Size());
            session = pool.CreateCaptureSession(item);
            session.IsCursorCaptureEnabled(false);
            session.StartCapture();
        }

        ~WindowPixels()
        {
            try { session.Close(); pool.Close(); }
            catch (winrt::hresult_error const&) {}
        }

        bool matches(double scale, winrt::Windows::UI::Color fill, winrt::Windows::UI::Color border)
        {
            return inspect([&](auto const&, auto const& mapped) noexcept
            {
                for (auto y : { 4, 16, 28 })
                    for (auto x : { 4, 32, 60 })
                    {
                        auto expected = (x == 32 && y == 16) ? fill : border;
                        auto pixel = static_cast<uint8_t*>(mapped.pData) + UINT(y * scale) * mapped.RowPitch + UINT(x * scale) * 4;
                        if (pixel[0] != expected.B || pixel[1] != expected.G || pixel[2] != expected.R) return false;
                    }
                return true;
            }, 64 * scale, 32 * scale);
        }

        // Read the series from the composed window, including any drawing
        // surfaces that RenderTargetBitmap would omit. Ignore antialiased edges.
        bool series(bool rising)
        {
            return inspect([&](auto const& desc, auto const& mapped) noexcept
            {
                unsigned count[2]{};
                double sum[2]{};
                for (UINT y = 0; y < desc.Height; ++y)
                {
                    auto row = static_cast<uint8_t const*>(mapped.pData) + y * mapped.RowPitch;
                    for (UINT x = 0; x < desc.Width; ++x)
                    {
                        auto p = row + 4 * x;
                        if (p[0] < 200 || p[1] > 55 || p[2] < 200 || p[3] < 220) continue;
                        auto side = x < desc.Width / 2 ? 0 : 1;
                        ++count[side];
                        sum[side] += y;
                    }
                }
                if (count[0] < 64 || count[1] < 64) return false;
                auto delta = sum[0] / count[0] - sum[1] / count[1];
                return (rising ? delta : -delta) > desc.Height * 0.12;
            });
        }

    private:
        template<class Predicate>
        bool inspect(Predicate predicate, double minWidth = 0, double minHeight = 0)
        {
            using Access = ::Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess;
            auto frame = pool.TryGetNextFrame();
            if (!frame) return false;
            winrt::com_ptr<ID3D11Texture2D> texture;
            winrt::check_hresult(frame.Surface().as<Access>()->GetInterface(IID_PPV_ARGS(texture.put())));
            D3D11_TEXTURE2D_DESC desc{};
            texture->GetDesc(&desc);
            if (desc.Width < minWidth || desc.Height < minHeight) throw winrt::hresult_invalid_argument();
            if (readback)
            {
                D3D11_TEXTURE2D_DESC previous{};
                readback->GetDesc(&previous);
                if (previous.Width != desc.Width || previous.Height != desc.Height) readback = nullptr;
            }
            if (!readback)
            {
                desc.Usage = D3D11_USAGE_STAGING;
                desc.BindFlags = desc.MiscFlags = 0;
                desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                winrt::check_hresult(device->CreateTexture2D(&desc, nullptr, readback.put()));
            }
            context->CopyResource(readback.get(), texture.get());
            D3D11_MAPPED_SUBRESOURCE mapped{};
            winrt::check_hresult(context->Map(readback.get(), 0, D3D11_MAP_READ, 0, &mapped));
            bool ok = predicate(desc, mapped);
            context->Unmap(readback.get(), 0);
            return ok;
        }

        winrt::com_ptr<ID3D11Device> device;
        winrt::com_ptr<ID3D11DeviceContext> context;
        winrt::com_ptr<ID3D11Texture2D> readback;
        capture::Direct3D11CaptureFramePool pool{ nullptr };
        capture::GraphicsCaptureSession session{ nullptr };
    };
}
