// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/LoadedImageSurface/LoadedImageSurface.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/LoadedImageSourceLoadCompletedEventArgs/LoadedImageSourceLoadCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"
#include <appmodel.h>
#include <shcore.h>
#include <shlwapi.h>
#include <wincodec.h>

#pragma comment(lib, "shlwapi.lib")

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    namespace
    {
        namespace streams = winrt::Windows::Storage::Streams;

        // Application URIs have no package resolver in an unpackaged host.
        // Resolve them against the executable, preserving URI escaping.
        streams::IRandomAccessStream local_image(winrt::Windows::Foundation::Uri uri)
        {
            UINT32 length{};
            if (uri.SchemeName() == L"ms-appx" && GetCurrentPackageFullName(&length, nullptr) == APPMODEL_ERROR_NO_PACKAGE)
            {
                std::wstring path(32768, 0);
                auto count = GetModuleFileNameW(nullptr, path.data(), DWORD(path.size()));
                if (!count || count >= path.size()) throw_last_error();
                DWORD size = count * 3 + 16;
                std::wstring base(size, 0);
                check_hresult(UrlCreateFromPathW(path.c_str(), base.data(), &size, 0));
                std::wstring relative{ uri.Path() };
                relative.erase(0, relative.find_first_not_of(L'/'));
                uri = winrt::Windows::Foundation::Uri(base.c_str(), relative);
            }
            if (uri.SchemeName() != L"file") return nullptr;
            DWORD lengthInChars = 32768;
            std::wstring file(lengthInChars, 0);
            check_hresult(PathCreateFromUrlW(uri.AbsoluteUri().c_str(), file.data(), &lengthInChars, 0));
            streams::IRandomAccessStream stream{ nullptr };
            check_hresult(CreateRandomAccessStreamOnFile(file.c_str(), GENERIC_READ, guid_of<streams::IRandomAccessStream>(),
                put_abi(stream)));
            return stream;
        }
    }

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
            check_hresult(scaler->Initialize(frame.get(), result.width, result.height, WICBitmapInterpolationModeFant));
            pixels = scaler.as<IWICBitmapSource>();
        }
        com_ptr<IWICBitmapSource> converted;
        check_hresult(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, pixels.get(), converted.put()));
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
        co_await resume_background();
        ImageData image;
        auto status = Status::Success;
        bool reading = !bytes;
        try
        {
            if (!bytes)
            {
                if (uri)
                {
                    stream = local_image(uri);
                    if (!stream) stream = co_await streams::RandomAccessStreamReference::CreateFromUri(uri).OpenReadAsync();
                }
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
