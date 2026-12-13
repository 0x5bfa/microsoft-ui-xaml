// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/ImageBrush/ImageBrush.mux.h"
#include "runtime/ImageSource/ImageSource.mux.h"
#include "runtime/ExceptionRoutedEventArgs/ExceptionRoutedEventArgs.mux.h"
#include "runtime/UIElement/UIElement.mux.h"
#include <d2d1_1.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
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
        bool ready = !!node->frame().pixels;
        frameToken = node->frameChanged.add([weak, current = observed, ready, hasEvents = !!bitmap || !!vector]() mutable
        {
            auto brush = weak.get();
            auto source = current.get();
            if (!brush || !source || brush->ImageSource() != source) return;
            bool available = !!get_self<implementation::ImageSource>(source)->frame().pixels;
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

    static mux::runtime::Rect visible_bounds(mux::runtime::Rect const& bounds)
    {
        auto owner = ImageBrush::PaintScope::current;
        mux::runtime::Rect area{ 0, 0, bounds.Width, bounds.Height };
        if (!owner) return area;
        auto inverse = owner->world_transform();
        if (!inverse.Invert()) return {};
        auto intersect = [&](mux::runtime::Rect const& rect, mux::runtime::Affine const& matrix)
        {
            float left = INFINITY, top = INFINITY, right = -INFINITY, bottom = -INFINITY;
            for (auto x : { rect.X, rect.X + rect.Width })
                for (auto y : { rect.Y, rect.Y + rect.Height })
                {
                    auto p = matrix.TransformPoint({ x, y });
                    left = std::min(left, p.x - bounds.X);
                    top = std::min(top, p.y - bounds.Y);
                    right = std::max(right, p.x - bounds.X);
                    bottom = std::max(bottom, p.y - bounds.Y);
                }
            left = std::max(left, area.X);
            top = std::max(top, area.Y);
            area = { left, top, std::max(0.f, std::min(right, area.X + area.Width) - left),
                std::max(0.f, std::min(bottom, area.Y + area.Height) - top) };
        };
        if (auto host = owner->host())
        {
            auto size = host->root.Size();
            intersect({ 0, 0, size.Width, size.Height }, inverse);
        }
        for (auto current = owner->self(); current; current = owner->node(current).visual_parent())
        {
            auto& node = owner->node(current);
            if (auto clip = node.local_clip()) intersect(*clip, node.world_transform() * inverse);
        }
        return area;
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
        auto area = source.try_as<Imaging::VirtualSurfaceImageSource>() ?
            visible_bounds(bounds) : mux::runtime::Rect{ 0, 0, bounds.Width, bounds.Height };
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

        node->visible_region({ left, top, right - left, bottom - top });
        if (!bitmap.pixels || bitmap.width > bitmap.pixels.Length() / 4 / bitmap.height) return {};

        // Drawing may run after the brush and its source have been released.
        return [bitmap, transform, rect, opacity](ID2D1RenderTarget* target)
        {
            com_ptr<ID2D1DeviceContext> context;
            check_hresult(target->QueryInterface(__uuidof(ID2D1DeviceContext), context.put_void()));
            auto properties = D2D1::BitmapProperties(D2D1::PixelFormat(
                DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            com_ptr<ID2D1Bitmap> pixels;
            check_hresult(target->CreateBitmap(D2D1::SizeU(bitmap.width, bitmap.height), bitmap.pixels.data(),
                bitmap.width * 4, properties, pixels.put()));
            com_ptr<ID2D1ImageBrush> result;
            D2D1_IMAGE_BRUSH_PROPERTIES image{ rect, D2D1_EXTEND_MODE_CLAMP, D2D1_EXTEND_MODE_CLAMP,
                D2D1_INTERPOLATION_MODE_LINEAR };
            auto brush = D2D1::BrushProperties(float(std::clamp(opacity, 0., 1.)), transform);
            check_hresult(context->CreateImageBrush(pixels.get(), &image, &brush, result.put()));
            return result.as<ID2D1Brush>();
        };
    }
}
