// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media.Imaging/BitmapSource/BitmapSource.h"
#include "xaml/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.h"
#include "xaml/Microsoft.UI.Xaml.Media/ImageSource/WicTransforms.h"
#include "thirdparty/TinyRGB/TinyRGB.h"
#include "core/diagnostics/XamlEtw.h"
#include <propkey.h>
#include <shcore.h>

namespace mux::runtime
{
    WICBitmapTransformOptions wic_image_orientation(IWICBitmapFrameDecode& frame) noexcept
    {
        winrt::com_ptr<IWICMetadataQueryReader> metadata;
        if (FAILED(frame.GetMetadataQueryReader(metadata.put()))) return WICBitmapTransformRotate0;

        PROPVARIANT property{};
        auto status = metadata->GetMetadataByName(L"System.Photo.Orientation", &property);
        auto orientation = SUCCEEDED(status) && property.vt == VT_UI2 ? property.uiVal : PHOTO_ORIENTATION_NORMAL;
        PropVariantClear(&property);
        switch (orientation)
        {
        case PHOTO_ORIENTATION_FLIPHORIZONTAL: return WICBitmapTransformFlipHorizontal;
        case PHOTO_ORIENTATION_ROTATE180: return WICBitmapTransformRotate180;
        case PHOTO_ORIENTATION_FLIPVERTICAL: return WICBitmapTransformFlipVertical;
        case PHOTO_ORIENTATION_TRANSPOSE:
            return WICBitmapTransformOptions(WICBitmapTransformRotate90 | WICBitmapTransformFlipVertical);
        case PHOTO_ORIENTATION_ROTATE270: return WICBitmapTransformRotate90;
        case PHOTO_ORIENTATION_TRANSVERSE:
            return WICBitmapTransformOptions(WICBitmapTransformRotate270 | WICBitmapTransformFlipVertical);
        case PHOTO_ORIENTATION_ROTATE90: return WICBitmapTransformRotate270;
        default: return WICBitmapTransformRotate0;
        }
    }

    static winrt::com_ptr<IWICColorTransform> wic_color_transform(
        IWICImagingFactory& factory, IWICBitmapFrameDecode& frame, IWICBitmapSource& pixels) noexcept
    {
        UINT count{};
        if (FAILED(frame.GetColorContexts(0, nullptr, &count)) || !count) return {};

        winrt::com_ptr<IWICColorContext> source;
        if (FAILED(factory.CreateColorContext(source.put()))) return {};
        auto context = source.get();
        WICColorContextType type{};
        if (FAILED(frame.GetColorContexts(1, &context, &count)) || !count ||
            FAILED(source->GetType(&type)) || type != WICColorContextProfile) return {};

        // The standard IEC profile and TinyRGB are already in the destination
        // color space. Only read the profile bytes when its size matches.
        constexpr UINT standardProfileSize = 3144;
        UINT length{};
        if (FAILED(source->GetProfileBytes(0, nullptr, &length))) return {};
        if (length == standardProfileSize || length == sizeof(s_facebookProfile))
        {
            std::array<BYTE, standardProfileSize> profile;
            if (FAILED(source->GetProfileBytes(length, profile.data(), &length))) return {};
            if ((length == standardProfileSize && std::memcmp(profile.data() + 0x34, "sRGB", 4) == 0) ||
                (length == sizeof(s_facebookProfile) && std::memcmp(profile.data(), s_facebookProfile, length) == 0))
                return {};
        }

        trace_image_color_transform();
        winrt::com_ptr<IWICColorContext> destination;
        winrt::com_ptr<IWICColorTransform> transform;
        if (FAILED(factory.CreateColorContext(destination.put())) ||
            FAILED(destination->InitializeFromExifColorSpace(1)) ||
            FAILED(factory.CreateColorTransformer(transform.put())) ||
            FAILED(transform->Initialize(&pixels, source.get(), destination.get(), GUID_WICPixelFormat32bppPBGRA)))
            return {};
        return transform;
    }

    winrt::com_ptr<IWICBitmapSource> convert_wic_pixels(
        IWICImagingFactory& factory, IWICBitmapFrameDecode& frame, IWICBitmapSource& pixels,
        WICBitmapTransformOptions orientation)
    {
        winrt::com_ptr<IWICBitmapSource> converted;
        if (auto transform = wic_color_transform(factory, frame, pixels))
            converted = transform.as<IWICBitmapSource>();
        else
        {
            // Unsupported or malformed color profiles fall back to format conversion.
            winrt::check_hresult(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, &pixels, converted.put()));
        }

        if (orientation == WICBitmapTransformRotate0) return converted;
        winrt::com_ptr<IWICBitmapFlipRotator> oriented;
        winrt::check_hresult(factory.CreateBitmapFlipRotator(oriented.put()));
        winrt::check_hresult(oriented->Initialize(converted.get(), orientation));
        return oriented.as<IWICBitmapSource>();
    }
}

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    ImageSource::Frame ImageSource::allocate(int64_t width, int64_t height)
    {
        if (width <= 0 || height <= 0 || width > 16384 || height > 16384)
            throw hresult_invalid_argument();
        uint32_t bytes = uint32_t(width * height * 4);
        winrt::Windows::Storage::Streams::Buffer buffer(bytes);
        buffer.Length(bytes);
        std::memset(buffer.data(), 0, bytes);
        return { uint32_t(width), uint32_t(height), buffer };
    }

    void ImageSource::watch(Controls::Image const& image, bool subscribe)
    {
        std::erase_if(views, [&](auto const& weak)
        {
            auto view = weak.get();
            return !view || view == image;
        });
        if (subscribe) views.emplace_back(image);
    }

    void ImageSource::invalidate()
    {
        auto snapshot = views;
        for (auto const& weak : snapshot)
            if (auto image = weak.get()) image.InvalidateMeasure();
        frameChanged();
    }
}

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    BitmapSource::Sequence BitmapSource::read_frame(Stream const& source, uint32_t index,
        int32_t requestedWidth, int32_t requestedHeight)
    {
        if (!source || !source.CanRead()) throw hresult_invalid_argument();
        com_ptr<IStream> input;
        check_hresult(CreateStreamOverRandomAccessStream(winrt::get_unknown(source), __uuidof(IStream), input.put_void()));
        auto factory = create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
        com_ptr<IWICBitmapDecoder> decoder;
        check_hresult(factory->CreateDecoderFromStream(input.get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.put()));
        com_ptr<IWICBitmapFrameDecode> frame;
        check_hresult(decoder->GetFrame(index, frame.put()));
        Sequence result;
        GUID format{};
        check_hresult(decoder->GetContainerFormat(&format));
        if (format == GUID_ContainerFormatGif)
        {
            check_hresult(decoder->GetFrameCount(&result.count));
            com_ptr<IWICMetadataQueryReader> metadata;
            PROPVARIANT interval{};
            if (SUCCEEDED(frame->GetMetadataQueryReader(metadata.put())) &&
                SUCCEEDED(metadata->GetMetadataByName(L"/grctlext/Delay", &interval)))
            {
                if (interval.vt == VT_UI2 && interval.uiVal >= 2)
                    result.delay = std::chrono::milliseconds(10 * interval.uiVal);
                PropVariantClear(&interval);
            }
        }
        UINT width{}, height{};
        check_hresult(frame->GetSize(&width, &height));
        if (requestedWidth < 0 || requestedHeight < 0 || !width || !height) throw hresult_invalid_argument();
        auto orientation = mux::runtime::wic_image_orientation(*frame.get());
        auto swapDimensions = mux::runtime::wic_swaps_dimensions(orientation);
        if (swapDimensions) std::swap(width, height);
        com_ptr<IWICBitmapSource> pixels = frame.as<IWICBitmapSource>();
        if (requestedWidth || requestedHeight)
        {
            auto scaledWidth = requestedWidth ? requestedWidth :
                std::max<int64_t>(1, int64_t(width) * requestedHeight / height);
            auto scaledHeight = requestedHeight ? requestedHeight :
                std::max<int64_t>(1, int64_t(height) * requestedWidth / width);
            result.first = allocate(scaledWidth, scaledHeight);
            com_ptr<IWICBitmapScaler> scaler;
            check_hresult(factory->CreateBitmapScaler(scaler.put()));
            auto targetWidth = result.first.width;
            auto targetHeight = result.first.height;
            if (swapDimensions) std::swap(targetWidth, targetHeight);
            check_hresult(scaler->Initialize(frame.get(), targetWidth, targetHeight, WICBitmapInterpolationModeFant));
            pixels = scaler.as<IWICBitmapSource>();
        }
        else result.first = allocate(width, height);
        auto converted = mux::runtime::convert_wic_pixels(*factory.get(), *frame.get(), *pixels.get(), orientation);
        auto& bitmap = result.first;
        check_hresult(converted->CopyPixels(nullptr, bitmap.width * 4, bitmap.pixels.Length(), bitmap.pixels.data()));
        return result;
    }

    void BitmapSource::publish(Frame frame)
    {
        current = std::move(frame);
        auto version = generation;
        update(PixelWidthDescriptor, Source::Inherited, box_value(int32_t(current.width)));
        if (version != generation) return;
        update(PixelHeightDescriptor, Source::Inherited, box_value(int32_t(current.height)));
        invalidate();
    }

    void BitmapSource::SetSource(Stream const& source)
    {
        tracking.check_thread();
        ++generation;
        publish(read_frame(source).first);
    }

    winrt::Windows::Foundation::IAsyncAction BitmapSource::SetSourceAsync(Stream source)
    {
        tracking.check_thread();
        auto lifetime = get_strong();
        auto version = ++generation;
        auto cancel = co_await get_cancellation_token();
        apartment_context ui;
        co_await resume_background();
        auto frame = read_frame(source).first;
        co_await ui;
        if (cancel()) throw hresult_canceled();
        if (version == generation) publish(std::move(frame));
    }
}
