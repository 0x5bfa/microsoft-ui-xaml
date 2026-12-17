// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_DOCUMENTPEERS)
    Image::Peer Image::OnCreateAutomationPeer()
    {
        return Automation::Peers::ImageAutomationPeer(self().as<Controls::Image>());
    }
#elif defined(WINUI_XAML_FROM_IMAGECASTING)
    casting::CastingSource Image::GetAsCastingSource()
    {
        tracking.check_thread();
        if (!sharing)
        {
            auto session = std::make_shared<Sharing::Session>();
            session->image = get_weak();
            session->queue = DispatcherQueue();
            session->source = make_self<Sharing::Controller>(session).as<casting::CastingSource>();
            sharing = std::make_shared<Sharing>();
            sharing->session = std::move(session);
            share_frame();
        }
        return sharing->session->source;
    }

    void Image::share_frame()
    {
        if (auto state = sharing)
        {
            // An off-tree image may finish decoding without another layout pass.
            auto bitmap = Source().try_as<Media::Imaging::BitmapImage>();
            if (state->observed.get() != bitmap)
            {
                state->opened.revoke();
                state->observed = bitmap;
                if (bitmap)
                {
                    state->opened = bitmap.ImageOpened(auto_revoke, [weak = get_weak()](auto const&, auto const&)
                    {
                        if (auto owner = weak.get()) owner->share_frame();
                    });
                }
            }
            auto session = state->session;
            try { session->publish(frame()); }
            catch (hresult_error const&)
            {
                // A disconnected renderer must not break local image layout.
                get_self<Sharing::Controller>(session->source)->EventNotify(MF_SHARING_ENGINE_EVENT_ERROR, 0, 0);
            }
        }
    }
#else
#include "xaml/hosting/AlphaMask.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Image/Image.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "xaml/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/VirtualSurfaceImageSource/VirtualSurfaceImageSource.h"
#include "xaml/Microsoft.UI.Xaml/ExceptionRoutedEventArgs/ExceptionRoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
#define WINUI_XAML_IMAGE
#include "xaml/Microsoft.UI.Xaml.Media/ImageSource/ImageSource.cpp"
#undef WINUI_XAML_IMAGE
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using VirtualImage = Media::Imaging::implementation::VirtualSurfaceImageSource;
    using SourceNode = Media::implementation::ImageSource;

    void Image::replaced(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replaced(key, old, next);
        if (&key != &SourceDescriptor) return;
        auto image = self().as<Controls::Image>();
        if (old) get_self<SourceNode>(old.as<Media::ImageSource>())->watch(image, false);
        if (next) get_self<SourceNode>(next.as<Media::ImageSource>())->watch(image, true);
        opened = false;
        if (sharing) share_frame();
    }

    void Image::failed(hstring const& message)
    {
        opened = false;
        auto args = make_self<Xaml::implementation::ExceptionRoutedEventArgs>(message);
        args->original.set(self());
        raise<Xaml::ExceptionRoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.Image.ImageFailed",
            self(), args.as<Xaml::ExceptionRoutedEventArgs>());
    }

    Image::Frame Image::frame()
    {
        auto value = Source();
        return value ? get_self<SourceNode>(value)->frame() : Frame{};
    }

    Image::Size Image::scaled(Frame const& bitmap, Size available)
    {
        if (!bitmap.width || !bitmap.height) return {};
        Size natural{ float(bitmap.width), float(bitmap.height) };
        auto mode = Stretch();
        if (mode == Media::Stretch::None || (!std::isfinite(available.Width) && !std::isfinite(available.Height)))
            return natural;
        float x = available.Width / natural.Width, y = available.Height / natural.Height;
        if (!std::isfinite(x)) x = y;
        if (!std::isfinite(y)) y = x;
        if (mode == Media::Stretch::Uniform) x = y = std::min(x, y);
        if (mode == Media::Stretch::UniformToFill) x = y = std::max(x, y);
        return { x * natural.Width, y * natural.Height };
    }

    Image::Size Image::MeasureOverride(Size const& available)
    {
        return scaled(frame(), available);
    }

    Image::Size Image::ArrangeOverride(Size const& size)
    {
        if (sharing) share_frame();
        auto source = Source();
        auto tiled = source ? source.try_as<Media::Imaging::VirtualSurfaceImageSource>() : nullptr;
        if (!opened && (tiled ? get_self<VirtualImage>(tiled)->ready() : !!frame().pixels))
        {
            opened = true;
            auto args = make_self<Xaml::implementation::RoutedEventArgs>();
            args->original.set(self());
            raise<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.Image.ImageOpened",
                self(), args.as<Xaml::RoutedEventArgs>());
        }
        return size;
    }

    void Image::render(Surface& surface, Rect const& rect, double opacity)
    {
        auto bitmap = frame();
        if (!bitmap.width || !bitmap.height || !rect.Width || !rect.Height) return;
        auto size = scaled(bitmap, { rect.Width, rect.Height });
        std::vector<VirtualImage::Tile> tiles;
        if (auto source = Source().try_as<Media::Imaging::VirtualSurfaceImageSource>())
        {
            auto image = get_self<VirtualImage>(source);
            auto area = VirtualImage::viewport(this, rect);
            auto sx = bitmap.width / size.Width, sy = bitmap.height / size.Height;
            Rect region{ (area.X - (rect.Width - size.Width) * .5f) * sx,
                (area.Y - (rect.Height - size.Height) * .5f) * sy, area.Width * sx, area.Height * sy };
            image->visible_region(region);
            tiles = image->snapshot(region);
            if (tiles.empty()) return;
        }
        else if (!bitmap.pixels) return;
        auto grid = NineGrid();
        Surface::Fill fill{ rect };
        auto mask = tint.get();
        fill.draw = [bitmap, tiles = std::move(tiles), size, rect, grid, opacity, monochrome = bool(mask)]
            (ID2D1RenderTarget* target, ID2D1Brush* brush)
        {
            auto edges = [](float size, float origin, double leading, double trailing)
            {
                float start = std::clamp(float(leading), 0.f, size);
                float end = std::clamp(size - float(trailing), start, size);
                return std::array{ origin, origin + start, origin + end, origin + size };
            };
            auto sx = edges(float(bitmap.width), 0, grid.Left, grid.Right);
            auto sy = edges(float(bitmap.height), 0, grid.Top, grid.Bottom);
            auto dx = edges(size.Width, (rect.Width - size.Width) / 2, grid.Left, grid.Right);
            auto dy = edges(size.Height, (rect.Height - size.Height) / 2, grid.Top, grid.Bottom);
            auto draw = [&](VirtualImage::Tile const& tile)
            {
                auto const& frame = tile.frame;
                auto stride = frame.width * 4;
                if (frame.pixels.Length() < stride * frame.height) throw hresult_invalid_argument();
                com_ptr<ID2D1Bitmap> source;
                auto properties = D2D1::BitmapProperties(D2D1::PixelFormat(
                    DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
                check_hresult(target->CreateBitmap(D2D1::SizeU(frame.width, frame.height),
                    frame.pixels.data(), stride, properties, source.put()));
                target->PushAxisAlignedClip(D2D1::RectF(0, 0, rect.Width, rect.Height), D2D1_ANTIALIAS_MODE_ALIASED);
                for (int y = 0; y < 3; ++y)
                {
                    for (int x = 0; x < 3; ++x)
                    {
                        if (sx[x] == sx[x + 1] || sy[y] == sy[y + 1]) continue;
                        auto left = std::max(sx[x], float(tile.x)), top = std::max(sy[y], float(tile.y));
                        auto right = std::min(sx[x + 1], float(tile.x + frame.width));
                        auto bottom = std::min(sy[y + 1], float(tile.y + frame.height));
                        if (right <= left || bottom <= top) continue;
                        auto project = [](float p, auto const& source, auto const& dest, int i)
                        {
                            return dest[i] + (p - source[i]) * (dest[i + 1] - dest[i]) / (source[i + 1] - source[i]);
                        };
                        auto destination = D2D1::RectF(project(left, sx, dx, x), project(top, sy, dy, y),
                            project(right, sx, dx, x), project(bottom, sy, dy, y));
                        auto area = D2D1::RectF(left - tile.x, top - tile.y, right - tile.x, bottom - tile.y);
                        if (monochrome)
                        {
                            auto previous = target->GetAntialiasMode();
                            target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
                            target->FillOpacityMask(source.get(), brush, D2D1_OPACITY_MASK_CONTENT_GRAPHICS, &destination, &area);
                            target->SetAntialiasMode(previous);
                        }
                        else target->DrawBitmap(source.get(), destination, float(opacity),
                            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, area);
                    }
                }
                target->PopAxisAlignedClip();
            };
            if (tiles.empty()) draw({ 0, 0, bitmap });
            else for (auto const& tile : tiles) draw(tile);
        };
        if (mask) surface.shape(fill, mask, opacity);
        else surface.submit(std::move(fill));
    }

    UI::Composition::CompositionBrush Image::GetAlphaMask()
    {
        tracking.check_thread();
        auto compositor = GetVisualInternal().Compositor();
        if (!mask || mask->brush.Compositor() != compositor)
            mask = std::make_shared<mux::runtime::AlphaMask>(compositor);
        mask->update(RenderSize(), layoutScale, [this](auto& frame, auto area, double opacity) { render(frame, area, opacity); });
        return mask->brush;
    }

    void Image::paint(Surface& surface, Rect const& rect, double opacity)
    {
        render(surface, rect, opacity);
        if (mask) mask->update(RenderSize(), layoutScale, [this](auto& frame, auto area, double alpha) { render(frame, area, alpha); });
    }

    Media::Stretch Image::DefaultStretch() { return Media::Stretch::Uniform; }
}
#endif
