// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.BitmapSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct BitmapSource : generated::BitmapSourceT<BitmapSource>
    {
        using Stream = winrt::Windows::Storage::Streams::IRandomAccessStream;
        void SetSource(Stream const&);
        winrt::Windows::Foundation::IAsyncAction SetSourceAsync(Stream);
    protected:
        static Frame allocate(int64_t width, int64_t height);
        static Frame decode(Stream const&);
        void publish(Frame);
        uint64_t generation{};
    };
}
