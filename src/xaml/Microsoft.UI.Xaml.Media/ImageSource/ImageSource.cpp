// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_IMAGE)
    void ImageSource::notify_failure(hstring const& message)
    {
        auto snapshot = views;
        for (auto const& weak : snapshot)
            if (auto image = weak.get(); image && image.Source() == get_strong().as<Media::ImageSource>())
                get_self<Controls::implementation::Image>(image)->failed(message);
    }
#elif defined(WINUI_XAML_BITMAPSOURCE)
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
#else
#include "Media.ImageSource.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    void ImageSource::visible_region(winrt::Windows::Foundation::Rect const&) {}

    ImageSource::Frame const& ImageSource::frame() const { return current; }
}
#endif
