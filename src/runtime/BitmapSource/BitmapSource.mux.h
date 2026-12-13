// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.BitmapSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct BitmapSource : generated::BitmapSourceT<BitmapSource>
    {
        using Stream = winrt::Windows::Storage::Streams::IRandomAccessStream;
        virtual void SetSource(Stream const&);
        virtual winrt::Windows::Foundation::IAsyncAction SetSourceAsync(Stream);
    protected:
        static Frame allocate(int64_t width, int64_t height);
        struct Sequence
        {
            Frame first;
            uint32_t count{ 1 };
            std::chrono::milliseconds delay{ 100 };
        };
        static Sequence read_frame(Stream const&, uint32_t index = 0, int32_t width = 0, int32_t height = 0);
        void publish(Frame);
        uint64_t generation{};
    };
}
