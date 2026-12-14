// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Imaging/SoftwareBitmapSource/SoftwareBitmapSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    void SoftwareBitmapSource::Close()
    {
        tracking.check_thread();
        if (closed) return;
        closed = true;
        ++generation;
        current = {};
        if (auto value = std::exchange(source, nullptr)) value.Close();
        invalidate();
    }

    winrt::Windows::Foundation::IAsyncAction SoftwareBitmapSource::SetBitmapAsync(Bitmap bitmap)
    {
        namespace images = winrt::Windows::Graphics::Imaging;
        tracking.check_thread();
        if (closed) throw hresult_error(RO_E_CLOSED);
        auto lifetime = get_strong();
        auto cancel = co_await get_cancellation_token();
        auto version = ++generation;
        Frame next;
        if (bitmap)
        {
            auto width = bitmap.PixelWidth(), height = bitmap.PixelHeight();
            next = allocate(width, height);
            apartment_context ui;
            co_await resume_background();
            auto copy = bitmap;
            if (bitmap.BitmapPixelFormat() != images::BitmapPixelFormat::Bgra8 ||
                bitmap.BitmapAlphaMode() != images::BitmapAlphaMode::Premultiplied)
                copy = Bitmap::Convert(bitmap, images::BitmapPixelFormat::Bgra8, images::BitmapAlphaMode::Premultiplied);
            copy.CopyToBuffer(next.pixels);
            co_await ui;
        }
        if (cancel() || generation != version) throw hresult_canceled();
        source = std::move(bitmap);
        current = std::move(next);
        invalidate();
    }
}
