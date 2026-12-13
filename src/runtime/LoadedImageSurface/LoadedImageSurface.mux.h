// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.LoadedImageSurface.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct LoadedImageSurface : mux::runtime::Tracked<LoadedImageSurface,
        LoadedImageSurfaceT<LoadedImageSurface, UI::Composition::ICompositionSurfaceFacade,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Uri = winrt::Windows::Foundation::Uri;
        using Size = winrt::Windows::Foundation::Size;
        using Stream = winrt::Windows::Storage::Streams::IRandomAccessStream;
        using Buffer = winrt::Windows::Storage::Streams::IBuffer;
        using Action = winrt::Windows::Foundation::IAsyncAction;
        using Surface = Media::LoadedImageSurface;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Surface, Media::LoadedImageSourceLoadCompletedEventArgs>;
        using Status = Media::LoadedImageSourceLoadStatus;
        using CompositionSurface = UI::Composition::ICompositionSurface;

        ~LoadedImageSurface();
        static Surface StartLoadFromUri(Uri const&, Size const& = {});
        static Surface StartLoadFromStream(Stream const&, Size const& = {});
        Size DecodedPhysicalSize();
        Size DecodedSize();
        Size NaturalSize();
        event_token LoadCompleted(Handler const&);
        void LoadCompleted(event_token const&) noexcept;
        CompositionSurface GetRealSurface();
        void Close();

    private:
        struct Device;
        struct ImageData
        {
            Size natural{};
            uint32_t width{}, height{};
            Buffer pixels{ nullptr };
        };
        static Surface start(Uri const&, Stream const&, Size const&);
        static Action load(weak_ref<LoadedImageSurface>, uint64_t revision, Uri, Stream, Buffer, Size, float);
        static ImageData decode(Buffer const&, Size const&, float scale);
        void reload(Stream const& stream = nullptr);
        void complete(Status);
        void create_surface();
        void draw(ImageData const&);
        void check_open();
        void release() noexcept;

        Uri uri{ nullptr };
        Buffer encoded{ nullptr };
        Action pending{ nullptr };
        Size maximum{}, natural{}, decoded{};
        float scale{ 1 };
        uint64_t revision{};
        bool closed{}, loading{};
        Xaml::XamlRoot::Changed_revoker resized;
        event_token lost{};
        int64_t token{};
        std::map<int64_t, mux::runtime::tracker_ref<Handler>> handlers;
        std::shared_ptr<Device> device;
        UI::Composition::CompositionDrawingSurface surface{ nullptr };
    };
}
