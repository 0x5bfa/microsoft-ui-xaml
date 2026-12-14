// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Imaging/BitmapSource/BitmapSource.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.mux.h"
#include <shcore.h>
#include <wincodec.h>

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
            check_hresult(scaler->Initialize(frame.get(), result.first.width, result.first.height,
                WICBitmapInterpolationModeFant));
            pixels = scaler.as<IWICBitmapSource>();
        }
        else result.first = allocate(width, height);
        com_ptr<IWICBitmapSource> converted;
        check_hresult(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, pixels.get(), converted.put()));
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
