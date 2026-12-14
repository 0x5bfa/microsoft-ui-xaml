// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ImageBrush/ImageBrush.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.mux.h"
#include "runtime/Microsoft.UI.Xaml/ExceptionRoutedEventArgs/ExceptionRoutedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/VirtualSurfaceImageSource/VirtualSurfaceImageSource.mux.h"
#include <d2d1_1.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    using VirtualImage = Imaging::implementation::VirtualSurfaceImageSource;

    static bool has_pixels(Media::ImageSource const& source)
    {
        if (auto image = source.try_as<Imaging::VirtualSurfaceImageSource>())
            return get_self<VirtualImage>(image)->ready();
        return !!get_self<implementation::ImageSource>(source)->frame().pixels;
    }

    ImageBrush::~ImageBrush() { detach(); }

    void ImageBrush::detach()
    {
        if (auto source = observed.get())
            get_self<implementation::ImageSource>(source)->frameChanged.remove(frameToken);
        observed = nullptr;
        frameToken = {};
        bitmapOpened.revoke();
        bitmapFailed.revoke();
        svgOpened.revoke();
        svgFailed.revoke();
    }

    void ImageBrush::replaced(Property const& property, Object const& previous, Object const& next)
    {
        TileBrush::replaced(property, previous, next);
        if (&property != &ImageSourceDescriptor) return;
        detach();
        if (!next) return;

        auto source = next.as<Media::ImageSource>();
        auto node = get_self<implementation::ImageSource>(source);
        auto weak = get_weak();
        observed = source;
        auto bitmap = source.try_as<Imaging::BitmapImage>();
        auto vector = source.try_as<Imaging::SvgImageSource>();
        auto loaded = [weak](auto const& sender, auto const&)
        {
            if (auto brush = weak.get(); brush && brush->ImageSource() == sender) brush->opened();
        };
        if (bitmap)
        {
            bitmapOpened = bitmap.ImageOpened(auto_revoke, loaded);
            bitmapFailed = bitmap.ImageFailed(auto_revoke, [weak](Object const& sender, Xaml::ExceptionRoutedEventArgs const& args)
            {
                if (auto brush = weak.get(); brush && brush->ImageSource() == sender) brush->failed(args.ErrorMessage());
            });
        }
        else if (vector)
        {
            svgOpened = vector.Opened(auto_revoke, loaded);
            svgFailed = vector.OpenFailed(auto_revoke, [weak](auto const& sender, Imaging::SvgImageSourceFailedEventArgs const& args)
            {
                if (auto brush = weak.get(); brush && brush->ImageSource() == sender)
                    brush->failed(L"Could not load SVG image (status " + to_hstring(int(args.Status())) + L").");
            });
        }
        // Animated bitmaps publish a new frame on every tick, but only
        // raise ImageOpened once per load. Other sources use the first frame.
        bool ready = has_pixels(source);
        frameToken = node->frameChanged.add([weak, current = observed, ready, hasEvents = !!bitmap || !!vector]() mutable
        {
            auto brush = weak.get();
            auto source = current.get();
            if (!brush || !source || brush->ImageSource() != source) return;
            bool available = has_pixels(source);
            bool notify = !hasEvents && !ready && available;
            ready = available;
            brush->invalidated(false);
            if (notify && brush->ImageSource() == source) brush->opened();
        });
        if (ready) opened();
    }

    void ImageBrush::opened()
    {
        auto owner = get_strong().as<Media::ImageBrush>();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(owner);
        queue_event<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Media.ImageBrush.ImageOpened",
            owner, args.as<Xaml::RoutedEventArgs>());
    }

    void ImageBrush::failed(hstring const& message)
    {
        auto owner = get_strong().as<Media::ImageBrush>();
        auto args = make_self<Xaml::implementation::ExceptionRoutedEventArgs>(message);
        args->original.set(owner);
        queue_event<Xaml::ExceptionRoutedEventHandler>(L"Microsoft.UI.Xaml.Media.ImageBrush.ImageFailed",
            owner, args.as<Xaml::ExceptionRoutedEventArgs>());
    }

    static com_ptr<ID2D1Bitmap> create_bitmap(ID2D1RenderTarget* target, ImageSource::Frame const& frame)
    {
        auto properties = D2D1::BitmapProperties(D2D1::PixelFormat(
            DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        com_ptr<ID2D1Bitmap> bitmap;
        check_hresult(target->CreateBitmap(D2D1::SizeU(frame.width, frame.height), frame.pixels.data(),
            frame.width * 4, properties, bitmap.put()));
        return bitmap;
    }

    static com_ptr<ID2D1Image> tile_image(ID2D1DeviceContext* context, std::vector<VirtualImage::Tile> const& tiles)
    {
        // Record the visible tiles as one image without switching the host's
        // active render target or allocating a bitmap the size of the source.
        com_ptr<ID2D1Device> device;
        context->GetDevice(device.put());
        com_ptr<ID2D1DeviceContext> recorder;
        check_hresult(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, recorder.put()));
        com_ptr<ID2D1CommandList> commands;
        check_hresult(recorder->CreateCommandList(commands.put()));
        recorder->SetTarget(commands.get());
        recorder->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        recorder->BeginDraw();
        for (auto const& tile : tiles)
        {
            auto bitmap = create_bitmap(recorder.get(), tile.frame);
            auto rect = D2D1::RectF(float(tile.x), float(tile.y), float(tile.x + tile.frame.width), float(tile.y + tile.frame.height));
            static_cast<ID2D1RenderTarget*>(recorder.get())->DrawBitmap(bitmap.get(), rect);
        }
        check_hresult(recorder->EndDraw());
        recorder->SetTarget(nullptr);
        check_hresult(commands->Close());
        return commands.as<ID2D1Image>();
    }

    ImageBrush::Paint ImageBrush::paint(winrt::Windows::Foundation::Rect const& bounds, double opacity)
    {
        auto source = ImageSource();
        if (!source || opacity <= 0 || bounds.Width <= 0 || bounds.Height <= 0) return {};
        auto node = get_self<implementation::ImageSource>(source);
        auto bitmap = node->frame();
        if (!bitmap.width || !bitmap.height) return {};
        auto transform = mapping(bounds.Width, bounds.Height, float(bitmap.width), float(bitmap.height));
        if (!transform.IsInvertible()) return {};

        // An image brush clamps to the source rectangle. Expand the rectangle
        // into transparent space where the transformed image leaves a gap,
        // instead of stretching the last pixel across the letterbox.
        auto rect = D2D1::RectF(0, 0, float(bitmap.width), float(bitmap.height));
        auto inverse = transform;
        inverse.Invert();
        float left = INFINITY, top = INFINITY, right = -INFINITY, bottom = -INFINITY;
        auto tiled = source.try_as<Imaging::VirtualSurfaceImageSource>();
        auto area = tiled ? VirtualImage::viewport(PaintScope::current, bounds) :
            winrt::Windows::Foundation::Rect{ 0, 0, bounds.Width, bounds.Height };
        if (area.Width <= 0 || area.Height <= 0)
        {
            node->visible_region({});
            return {};
        }
        for (auto x : { area.X, area.X + area.Width })
            for (auto y : { area.Y, area.Y + area.Height })
            {
                auto p = inverse.TransformPoint({ x, y });
                left = std::min(left, p.x);
                top = std::min(top, p.y);
                right = std::max(right, p.x);
                bottom = std::max(bottom, p.y);
                if (p.x < -.001f) rect.left = -1;
                if (p.y < -.001f) rect.top = -1;
                if (p.x > bitmap.width + .001f) rect.right = float(bitmap.width) + 1;
                if (p.y > bitmap.height + .001f) rect.bottom = float(bitmap.height) + 1;
            }

        winrt::Windows::Foundation::Rect region{ left, top, right - left, bottom - top };
        node->visible_region(region);
        std::vector<VirtualImage::Tile> tiles;
        if (tiled)
        {
            tiles = get_self<VirtualImage>(tiled)->snapshot(region);
            if (tiles.empty()) return {};
        }
        else if (!bitmap.pixels || bitmap.width > bitmap.pixels.Length() / 4 / bitmap.height) return {};

        // Drawing may run after the brush and its source have been released.
        return [bitmap, tiles = std::move(tiles), transform, rect, opacity](ID2D1RenderTarget* target)
        {
            com_ptr<ID2D1DeviceContext> context;
            check_hresult(target->QueryInterface(__uuidof(ID2D1DeviceContext), context.put_void()));
            auto pixels = tiles.empty() ? create_bitmap(target, bitmap).as<ID2D1Image>() : tile_image(context.get(), tiles);
            com_ptr<ID2D1ImageBrush> result;
            D2D1_IMAGE_BRUSH_PROPERTIES image{ rect, D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_CLAMP,
                D2D1_INTERPOLATION_MODE_LINEAR };
            auto brush = D2D1::BrushProperties(float(std::clamp(opacity, 0., 1.)), transform);
            check_hresult(context->CreateImageBrush(pixels.get(), &image, &brush, result.put()));
            return result.as<ID2D1Brush>();
        };
    }
}
