// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_IMAGESURFACEDEVICE)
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
#else
#include "xaml/Microsoft.UI.Xaml.Media/LoadedImageSurface/LoadedImageSurface.h"
#include "xaml/Microsoft.UI.Xaml.Media/ImageSource/WicTransforms.h"
#include "xaml/Microsoft.UI.Xaml.Media/LoadedImageSourceLoadCompletedEventArgs/LoadedImageSourceLoadCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.h"
#include "xaml/Microsoft.UI.Xaml/Resources/ResourceStream.h"
#include <shcore.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    namespace streams = winrt::Windows::Storage::Streams;

    LoadedImageSurface::Surface LoadedImageSurface::StartLoadFromUri(Uri const& value, Size const& maximum)
    {
        if (!value) throw hresult_invalid_argument();
        return start(value, nullptr, maximum);
    }

    LoadedImageSurface::Surface LoadedImageSurface::StartLoadFromStream(Stream const& value, Size const& maximum)
    {
        if (!value || !value.CanRead() || value.Size() > UINT32_MAX) throw hresult_invalid_argument();
        return start(nullptr, value, maximum);
    }

    LoadedImageSurface::Surface LoadedImageSurface::start(Uri const& uri, Stream const& stream, Size const& maximum)
    {
        if (!(maximum.Width >= 0 && maximum.Height >= 0) || !std::isfinite(maximum.Width) || !std::isfinite(maximum.Height))
            throw hresult_invalid_argument();
        auto& manager = Hosting::implementation::WindowsXamlManager::current();
        auto result = make_self<LoadedImageSurface>();
        result->uri = uri;
        result->maximum = maximum;
        auto weak = result->get_weak();
        for (auto const& reference : manager.roots)
        {
            auto island = reference.get();
            if (!island) continue;
            auto host = get_self<Hosting::implementation::DesktopWindowXamlSource>(island)->host;
            if (!host || host->closing) continue;
            result->scale = float(host->root.RasterizationScale());
            result->resized = host->root.Changed(auto_revoke, [weak](Xaml::XamlRoot const& root, auto const&)
            {
                auto owner = weak.get();
                float scale = float(root.RasterizationScale());
                if (!owner || owner->closed || !(scale > 0) || scale == owner->scale) return;
                owner->scale = scale;
                if (owner->uri) owner->encoded = nullptr; // Re-resolve scale-qualified package resources.
                if (!owner->loading) owner->reload();
            });
            break;
        }
        result->create_surface();
        result->lost = CompositionTarget::SurfaceContentsLost([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && !owner->closed && !owner->loading && (owner->encoded || owner->uri))
                owner->reload();
        });
        result->reload(stream);
        return result.as<Surface>();
    }

    LoadedImageSurface::ImageData LoadedImageSurface::decode(Buffer const& buffer, Size const& maximum, float scale)
    {
        if (!buffer || !buffer.Length()) throw_hresult(WINCODEC_ERR_BADIMAGE);
        auto factory = create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
        com_ptr<IWICStream> memory;
        check_hresult(factory->CreateStream(memory.put()));
        check_hresult(memory->InitializeFromMemory(buffer.data(), buffer.Length()));
        com_ptr<IWICBitmapDecoder> decoder;
        check_hresult(factory->CreateDecoderFromStream(memory.get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.put()));
        com_ptr<IWICBitmapFrameDecode> frame;
        check_hresult(decoder->GetFrame(0, frame.put()));
        UINT width{}, height{};
        check_hresult(frame->GetSize(&width, &height));
        if (!width || !height) throw_hresult(WINCODEC_ERR_BADIMAGE);
        auto orientation = mux::runtime::wic_image_orientation(*frame.get());
        auto swapDimensions = mux::runtime::wic_swaps_dimensions(orientation);
        if (swapDimensions) std::swap(width, height);

        // A zero limit leaves that dimension unconstrained. Round the limits
        // up to physical pixels before computing the common downscale ratio.
        float ratio = 1;
        if (maximum.Width > 0) ratio = std::min(ratio, std::ceil(maximum.Width * scale) / width);
        if (maximum.Height > 0) ratio = std::min(ratio, std::ceil(maximum.Height * scale) / height);
        ImageData result;
        result.natural = { float(width), float(height) };
        auto w = std::max(1.f, std::round(width * ratio));
        auto h = std::max(1.f, std::round(height * ratio));
        if (double(w) * h > UINT32_MAX / 4) throw std::bad_alloc();
        result.width = uint32_t(w);
        result.height = uint32_t(h);
        auto pixels = frame.as<IWICBitmapSource>();
        if (result.width != width || result.height != height)
        {
            com_ptr<IWICBitmapScaler> scaler;
            check_hresult(factory->CreateBitmapScaler(scaler.put()));
            auto targetWidth = result.width;
            auto targetHeight = result.height;
            if (swapDimensions) std::swap(targetWidth, targetHeight);
            check_hresult(scaler->Initialize(frame.get(), targetWidth, targetHeight, WICBitmapInterpolationModeFant));
            pixels = scaler.as<IWICBitmapSource>();
        }
        auto converted = mux::runtime::convert_wic_pixels(*factory.get(), *frame.get(), *pixels.get(), orientation);
        uint32_t bytes = result.width * result.height * 4;
        result.pixels = streams::Buffer(bytes);
        result.pixels.Length(bytes);
        check_hresult(converted->CopyPixels(nullptr, result.width * 4, bytes, result.pixels.data()));
        return result;
    }

    void LoadedImageSurface::reload(Stream const& stream)
    {
        loading = true;
        pending = load(get_weak(), ++revision, uri, stream, encoded, maximum, scale);
    }

    LoadedImageSurface::Action LoadedImageSurface::load(weak_ref<LoadedImageSurface> weak, uint64_t version,
        Uri uri, Stream stream, Buffer bytes, Size maximum, float scale)
    {
        auto cancel = co_await get_cancellation_token();
        cancel.enable_propagation();
        apartment_context ui;
        ImageData image;
        auto status = Status::Success;
        bool reading = !bytes;
        try
        {
            auto resource = bytes ? nullptr : mux::runtime::image_resource(uri);
            co_await resume_background();
            if (!bytes)
            {
                if (uri) stream = co_await mux::runtime::open_image_stream(uri, resource);
                if (!stream || !stream.CanRead() || stream.Size() > UINT32_MAX) throw hresult_invalid_argument();
                auto size = uint32_t(stream.Size());
                if (size)
                {
                    auto input = stream.GetInputStreamAt(0);
                    bytes = co_await input.ReadAsync(streams::Buffer(size), size, streams::InputStreamOptions::None);
                }
                stream = nullptr;
                reading = false;
            }
            if (cancel()) co_return;
            image = decode(bytes, maximum, scale);
        }
        catch (hresult_error const& error)
        {
            status = reading && uri ? Status::NetworkError :
                HRESULT_FACILITY(error.code().value) == HRESULT_FACILITY(WINCODEC_ERR_BADIMAGE) ? Status::InvalidFormat : Status::Other;
        }
        catch (...) { status = Status::Other; }
        if (cancel()) co_return;
        co_await ui;
        auto owner = weak.get();
        if (!owner || owner->closed || owner->revision != version) co_return;
        owner->loading = false;
        if (bytes && (!uri || owner->scale == scale)) owner->encoded = bytes;
        if (owner->scale != scale && (owner->encoded || uri))
        {
            owner->reload();
            co_return;
        }
        if (status == Status::Success)
        {
            owner->natural = image.natural;
            try
            {
                owner->draw(image);
                owner->decoded = { float(image.width), float(image.height) };
            }
            catch (hresult_error const& error)
            {
                auto hr = error.code();
                if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET || hr == D2DERR_RECREATE_TARGET)
                {
                    try
                    {
                        owner->draw(image);
                        owner->decoded = { float(image.width), float(image.height) };
                    }
                    catch (...) { status = Status::Other; }
                }
                else status = Status::Other;
            }
            catch (...) { status = Status::Other; }
        }
        if (!owner->closed && owner->revision == version) owner->complete(status);
    }

    void LoadedImageSurface::check_open()
    {
        tracking.check_thread();
        if (closed) throw hresult_error(RO_E_CLOSED);
    }

    LoadedImageSurface::Size LoadedImageSurface::NaturalSize()
    {
        check_open();
        return { natural.Width / scale, natural.Height / scale };
    }

    LoadedImageSurface::Size LoadedImageSurface::DecodedSize()
    {
        check_open();
        return { decoded.Width / scale, decoded.Height / scale };
    }

    LoadedImageSurface::Size LoadedImageSurface::DecodedPhysicalSize()
    {
        check_open();
        return decoded;
    }

    event_token LoadedImageSurface::LoadCompleted(Handler const& handler)
    {
        check_open();
        if (!handler) throw hresult_invalid_argument();
        auto id = ++token;
        handlers.try_emplace(id, tracking).first->second.set(handler);
        return { id };
    }

    void LoadedImageSurface::LoadCompleted(event_token const& value) noexcept
    {
        handlers.erase(value.value);
    }

    void LoadedImageSurface::complete(Status status)
    {
        auto owner = get_strong().as<Surface>();
        auto args = make<LoadedImageSourceLoadCompletedEventArgs>(status).as<Media::LoadedImageSourceLoadCompletedEventArgs>();
        // Allow Close and removal inside the callback. New handlers participate
        // in the next load (for example after a DPI or device change).
        auto limit = token;
        int64_t previous{};
        while (!closed)
        {
            auto it = handlers.upper_bound(previous);
            if (it == handlers.end() || it->first > limit) break;
            previous = it->first;
            if (auto handler = it->second.get()) handler(owner, args);
        }
    }

    void LoadedImageSurface::release() noexcept
    {
        if (closed) return;
        closed = true;
        ++revision;
        resized.revoke();
        if (lost) CompositionTarget::SurfaceContentsLost(lost);
        handlers.clear();
        try { if (pending && loading) pending.Cancel(); }
        catch (hresult_error const&) {}
        pending = nullptr;
        encoded = nullptr;
        uri = nullptr;
        try { if (surface) surface.Close(); }
        catch (hresult_error const&) {}
        surface = nullptr;
        device.reset();
    }

    void LoadedImageSurface::Close()
    {
        check_open();
        release();
    }

    LoadedImageSurface::~LoadedImageSurface() { release(); }
}
#endif
