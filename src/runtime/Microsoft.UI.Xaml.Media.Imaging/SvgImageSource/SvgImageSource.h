// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Imaging.SvgImageSource.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    struct SvgImageSource : generated::SvgImageSourceT<SvgImageSource>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        using Stream = winrt::Windows::Storage::Streams::IRandomAccessStream;
        using Operation = winrt::Windows::Foundation::IAsyncOperation<Imaging::SvgImageSourceLoadStatus>;
        SvgImageSource() = default;
        explicit SvgImageSource(Uri const& uri) { UriSource(uri); }
        static double DefaultRasterizePixelWidth() { return NAN; }
        static double DefaultRasterizePixelHeight() { return NAN; }
        Operation SetSourceAsync(Stream const&);
        void replaced(Property const&, Object const&, Object const&) override;
    private:
        Operation load(Uri, Stream);
        static Frame decode(Stream const&, double, double);
        Stream source{ nullptr };
        uint64_t generation{};
    };
}
