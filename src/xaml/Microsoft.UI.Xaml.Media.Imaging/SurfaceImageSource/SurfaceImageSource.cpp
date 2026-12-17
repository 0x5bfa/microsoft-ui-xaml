// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/SurfaceImageSource/SurfaceImageSource.h"
#include "xaml/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.h"
#include <d3d11.h>
#include <d3d10.h>
#include <d2d1_3.h>
#include <map>
#include <mutex>

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    namespace surfaces
    {
        constexpr HRESULT contentsLost = HRESULT(0x802b0020u); // E_SURFACE_CONTENTS_LOST

        // Only one drawing batch per device may be active. Suspended batches
        // retain their own textures and give up the device until ResumeDraw.
        struct Device
        {
            com_ptr<ID3D11Device> d3d;
            com_ptr<ID2D1Device> d2d;
            std::mutex gate;
            void* active{};
            com_ptr<ID2D1DeviceContext> batch;
            bool multithreaded{};

            explicit Device(com_ptr<::IUnknown> const& identity)
            {
                com_ptr<IDXGIDevice> dxgi;
                d2d = identity.try_as<ID2D1Device>();
                if (d2d)
                {
                    check_hresult(d2d.as<ID2D1Device2>()->GetDxgiDevice(dxgi.put()));
                    com_ptr<ID2D1Factory> factory;
                    d2d->GetFactory(factory.put());
                    multithreaded = factory.as<ID2D1Multithread>()->GetMultithreadProtected();
                }
                else
                {
                    dxgi = identity.as<IDXGIDevice>();
                    multithreaded = true;
                }
                d3d = dxgi.as<ID3D11Device>();
                multithreaded = multithreaded && dxgi.as<ID3D10Multithread>()->GetMultithreadProtected();
            }

            void acquire(void* token, com_ptr<ID2D1DeviceContext> const& context)
            {
                std::scoped_lock lock(gate);
                if (active) throw hresult_error(E_FAIL);
                active = token;
                batch = context;
            }

            void release(void* token)
            {
                std::scoped_lock lock(gate);
                if (active != token) return;
                batch = nullptr;
                active = nullptr;
            }
        };

        static std::shared_ptr<Device> lookup(::IUnknown* value, bool create)
        {
            if (!value) throw hresult_invalid_argument();
            com_ptr<::IUnknown> identity;
            check_hresult(value->QueryInterface(__uuidof(::IUnknown), identity.put_void()));
            static std::mutex gate;
            static std::map<::IUnknown*, std::weak_ptr<Device>> devices;
            std::scoped_lock lock(gate);
            std::erase_if(devices, [](auto const& pair) { return pair.second.expired(); });
            auto it = devices.find(identity.get());
            if (it != devices.end())
                if (auto existing = it->second.lock()) return existing;
            if (!create) return {};
            auto result = std::make_shared<Device>(identity);
            devices[identity.get()] = result;
            return result;
        }

        HRESULT flush(::IUnknown* value) noexcept try
        {
            if (auto device = lookup(value, false))
            {
                com_ptr<ID2D1DeviceContext> batch;
                {
                    std::scoped_lock lock(device->gate);
                    batch = device->batch;
                }
                if (batch) check_hresult(batch->Flush());
                com_ptr<ID3D11DeviceContext> immediate;
                device->d3d->GetImmediateContext(immediate.put());
                immediate->Flush();
            }
            return S_OK;
        }
        catch (...) { return to_hresult(); }
    }

    struct SurfaceImageSource::Drawing
    {
        std::mutex gate;
        std::optional<bool> direct;
        bool opaque{}, suspended{}, lost{};
        std::shared_ptr<surfaces::Device> device;
        com_ptr<ID3D11Texture2D> texture;
        com_ptr<ID2D1DeviceContext> batch;
        RECT rect{};

        void select(bool d2d)
        {
            if (direct && *direct != d2d) throw hresult_illegal_method_call();
            direct = d2d;
        }

        void reset()
        {
            if (device) device->release(this);
            batch = nullptr;
            texture = nullptr;
            suspended = false;
        }

        ~Drawing() { reset(); }

        void start(RECT const& update, REFIID iid, void** output)
        {
            rect = update;
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width = update.right - update.left;
            desc.Height = update.bottom - update.top;
            desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
            desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
            check_hresult(device->d3d->CreateTexture2D(&desc, nullptr, texture.put()));
            if (device->d2d)
            {
                check_hresult(device->d2d->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, batch.put()));
                auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET,
                    D2D1::PixelFormat(desc.Format, opaque ? D2D1_ALPHA_MODE_IGNORE : D2D1_ALPHA_MODE_PREMULTIPLIED));
                com_ptr<ID2D1Bitmap1> target;
                check_hresult(batch->CreateBitmapFromDxgiSurface(texture.as<IDXGISurface>().get(), &properties, target.put()));
                batch->SetTarget(target.get());
            }
            device->acquire(this, batch);
            if (batch)
            {
                check_hresult(batch->QueryInterface(iid, output));
                batch->BeginDraw();
            }
            else check_hresult(texture->QueryInterface(iid, output));
        }

        Frame read()
        {
            if (batch)
            {
                check_hresult(batch->EndDraw());
                batch->SetTarget(nullptr);
            }
            D3D11_TEXTURE2D_DESC desc{};
            texture->GetDesc(&desc);
            desc.BindFlags = 0;
            desc.Usage = D3D11_USAGE_STAGING;
            desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            com_ptr<ID3D11Texture2D> staging;
            check_hresult(device->d3d->CreateTexture2D(&desc, nullptr, staging.put()));
            com_ptr<ID3D11DeviceContext> immediate;
            device->d3d->GetImmediateContext(immediate.put());
            immediate->CopyResource(staging.get(), texture.get());

            auto next = allocate(desc.Width, desc.Height);
            auto pixels = next.pixels.data();
            D3D11_MAPPED_SUBRESOURCE data{};
            check_hresult(immediate->Map(staging.get(), 0, D3D11_MAP_READ, 0, &data));
            for (uint32_t y = 0; y < desc.Height; ++y)
            {
                auto row = pixels + y * desc.Width * 4;
                std::memcpy(row, static_cast<uint8_t*>(data.pData) + size_t(y) * data.RowPitch, desc.Width * 4);
                if (opaque) for (uint32_t x = 0; x < desc.Width; ++x) row[x * 4 + 3] = 255;
            }
            immediate->Unmap(staging.get(), 0);
            return next;
        }
    };

    SurfaceImageSource::SurfaceImageSource() : state(std::make_unique<Drawing>()) {}

    SurfaceImageSource::SurfaceImageSource(int32_t width, int32_t height, bool opaque) : SurfaceImageSource()
    {
        initialize(width, height, opaque);
    }

    void SurfaceImageSource::initialize(int32_t width, int32_t height, bool opaque)
    {
        if (width < 0 || height < 0) throw hresult_invalid_argument();
        current = { uint32_t(width), uint32_t(height), nullptr };
        state->opaque = opaque;
        lost = Media::implementation::CompositionTarget::SurfaceContentsLost(
            [weak = public_weak<SurfaceImageSource>()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->contents_lost();
            });
    }

    SurfaceImageSource::~SurfaceImageSource()
    {
        if (lost) Media::implementation::CompositionTarget::SurfaceContentsLost(lost);
    }

    int32_t SurfaceImageSource::query_interface_tearoff(guid const& id, void** result) const noexcept
    {
        if (id == guid{ __uuidof(surfaces::Direct2D) })
        {
            *result = static_cast<surfaces::Direct2D*>(&direct);
            direct.AddRef();
            return S_OK;
        }
        if (id != guid{ __uuidof(surfaces::Native) }) return E_NOINTERFACE;
        if (!on_ui_thread()) return RPC_E_WRONG_THREAD;
        *result = static_cast<surfaces::Native*>(&native);
        native.AddRef();
        return S_OK;
    }

    HRESULT SurfaceImageSource::set_device(::IUnknown* value, bool d2d) noexcept try
    {
        if (!on_ui_thread()) return RPC_E_WRONG_THREAD;
        std::scoped_lock lock(state->gate);
        state->select(d2d);
        if (state->texture) return E_FAIL;
        state->device = value ? surfaces::lookup(value, true) : nullptr;
        state->lost = false;
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT SurfaceImageSource::begin(RECT const& rect, REFIID iid, void** value, POINT* offset, bool d2d) noexcept try
    {
        if (!value || !offset) return E_POINTER;
        *value = nullptr;
        *offset = {};
        if (!d2d && !on_ui_thread()) return RPC_E_WRONG_THREAD;
        std::scoped_lock lock(state->gate);
        state->select(d2d);
        if (!state->device || state->texture) return E_FAIL;
        if (!on_ui_thread() && !state->device->multithreaded) return E_FAIL;
        if (rect.left < 0 || rect.top < 0 || rect.right <= rect.left || rect.bottom <= rect.top ||
            rect.right > LONG(current.width) || rect.bottom > LONG(current.height)) return E_INVALIDARG;
        if (state->lost && d2d) return surfaces::contentsLost;
        try { state->start(rect, iid, value); }
        catch (...) { state->reset(); throw; }
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT SurfaceImageSource::end(bool d2d) noexcept try
    {
        if (!on_ui_thread()) return RPC_E_WRONG_THREAD;
        RECT rect;
        {
            std::scoped_lock lock(state->gate);
            state->select(d2d);
            if (!state->texture || state->suspended) return E_FAIL;
            rect = state->rect;
            try { store(rect, state->read()); }
            catch (...) { state->reset(); throw; }
            state->reset();
        }
        invalidate();
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT SurfaceImageSource::suspend(bool pause) noexcept try
    {
        std::scoped_lock lock(state->gate);
        state->select(true);
        if (state->lost) return surfaces::contentsLost;
        if (!state->texture || state->suspended == pause) return E_FAIL;
        if (!on_ui_thread() && !state->device->multithreaded) return E_FAIL;
        if (pause)
        {
            if (state->batch) check_hresult(state->batch->Flush());
            state->device->release(state.get());
        }
        else state->device->acquire(state.get(), state->batch);
        state->suspended = pause;
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    LONG SurfaceImageSource::max_texture_size()
    {
        std::scoped_lock lock(state->gate);
        auto level = state->device ? state->device->d3d->GetFeatureLevel() : D3D_FEATURE_LEVEL_11_0;
        if (level >= D3D_FEATURE_LEVEL_11_0) return D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION;
        if (level >= D3D_FEATURE_LEVEL_10_0) return 8192;
        return level >= D3D_FEATURE_LEVEL_9_3 ? 4096 : 2048;
    }

    bool SurfaceImageSource::drawing()
    {
        std::scoped_lock lock(state->gate);
        return !!state->texture;
    }

    void SurfaceImageSource::contents_lost()
    {
        {
            std::scoped_lock lock(state->gate);
            state->lost = true;
            state->reset();
            current.pixels = nullptr;
        }
        invalidate();
    }

    SurfaceImageSource::Frame SurfaceImageSource::compose(
        RECT const& area, Frame const& previous, RECT const& update, Frame const& pixels)
    {
        if (EqualRect(&area, &update)) return pixels;
        auto next = allocate(area.right - area.left, area.bottom - area.top);
        auto target = next.pixels.data();
        if (previous.pixels)
        {
            auto old = previous.pixels.data();
            auto bytes = std::min(next.width, previous.width) * 4;
            for (uint32_t y = 0; y < std::min(next.height, previous.height); ++y)
                std::memcpy(target + y * next.width * 4, old + y * previous.width * 4, bytes);
        }
        RECT overlap{};
        if (IntersectRect(&overlap, &area, &update))
        {
            auto source = pixels.pixels.data();
            for (LONG y = overlap.top; y < overlap.bottom; ++y)
            {
                auto dst = (y - area.top) * next.width + (overlap.left - area.left);
                auto src = (y - update.top) * pixels.width + (overlap.left - update.left);
                std::memcpy(target + dst * 4, source + src * 4, (overlap.right - overlap.left) * 4);
            }
        }
        return next;
    }

    void SurfaceImageSource::store(RECT const& update, Frame const& pixels)
    {
        current = compose({ 0, 0, LONG(current.width), LONG(current.height) }, current, update, pixels);
    }

    void SurfaceImageSource::resize(int32_t width, int32_t height)
    {
        if (width < 0 || height < 0) throw hresult_invalid_argument();
        std::scoped_lock lock(state->gate);
        if (state->texture) throw hresult_error(E_FAIL);
        current = { uint32_t(width), uint32_t(height), nullptr };
    }

    bool SurfaceImageSource::on_ui_thread() const { return thread == GetCurrentThreadId(); }
}
