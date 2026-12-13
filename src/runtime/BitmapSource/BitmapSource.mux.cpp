// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/BitmapSource/BitmapSource.mux.h"
#include "runtime/ImageSource/ImageSource.mux.h"
#include <shcore.h>
#include <wincodec.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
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
    }
}

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    BitmapSource::Frame BitmapSource::allocate(int64_t width, int64_t height)
    {
        if (width <= 0 || height <= 0 || width > 16384 || height > 16384)
            throw hresult_invalid_argument();
        uint32_t bytes = uint32_t(width * height * 4);
        winrt::Windows::Storage::Streams::Buffer buffer(bytes);
        buffer.Length(bytes);
        std::memset(buffer.data(), 0, bytes);
        return { uint32_t(width), uint32_t(height), buffer };
    }

    BitmapSource::Frame BitmapSource::decode(Stream const& source)
    {
        if (!source || !source.CanRead()) throw hresult_invalid_argument();
        com_ptr<IStream> input;
        check_hresult(CreateStreamOverRandomAccessStream(winrt::get_unknown(source), __uuidof(IStream), input.put_void()));
        auto factory = create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
        com_ptr<IWICBitmapDecoder> decoder;
        check_hresult(factory->CreateDecoderFromStream(input.get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.put()));
        com_ptr<IWICBitmapFrameDecode> frame;
        check_hresult(decoder->GetFrame(0, frame.put()));
        UINT width{}, height{};
        check_hresult(frame->GetSize(&width, &height));
        auto result = allocate(width, height);
        com_ptr<IWICBitmapSource> converted;
        check_hresult(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA, frame.get(), converted.put()));
        check_hresult(converted->CopyPixels(nullptr, width * 4, result.pixels.Length(), result.pixels.data()));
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
        publish(decode(source));
    }

    winrt::Windows::Foundation::IAsyncAction BitmapSource::SetSourceAsync(Stream source)
    {
        tracking.check_thread();
        auto lifetime = get_strong();
        auto version = ++generation;
        auto cancel = co_await get_cancellation_token();
        apartment_context ui;
        co_await resume_background();
        auto frame = decode(source);
        co_await ui;
        if (cancel()) throw hresult_canceled();
        if (version == generation) publish(std::move(frame));
    }
}
