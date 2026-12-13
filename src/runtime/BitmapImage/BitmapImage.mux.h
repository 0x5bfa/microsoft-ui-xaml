// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.BitmapImage.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct BitmapImage : generated::BitmapImageT<BitmapImage>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        using Timer = winrt::Microsoft::UI::Dispatching::DispatcherQueueTimer;
        BitmapImage() = default;
        explicit BitmapImage(Uri const& uri) { UriSource(uri); }
        static bool DefaultAutoPlay() { return true; }
        void replaced(Property const&, Object const&, Object const&) override;
        void Play();
        void Stop();
        void SetSource(Stream const&) override;
        winrt::Windows::Foundation::IAsyncAction SetSourceAsync(Stream) override;
    private:
        void progress(int32_t);
        void failed(hstring const&);
        uint64_t begin_load();
        void display(Stream const&, Sequence&&, uint64_t);
        winrt::Windows::Foundation::IAsyncAction load(Uri, Stream, uint64_t);
        winrt::fire_and_forget advance();
        Stream animation{ nullptr };
        Timer timer{ nullptr };
        uint32_t index{}, count{};
        std::chrono::milliseconds delay{};
    };
}
