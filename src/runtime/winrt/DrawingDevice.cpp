// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/CompositionTarget/CompositionTarget.mux.h"
#include "runtime/winrt/Host.h"
#include "Host.h"
#include <d3d11.h>
#include <d2d1_1.h>
#include "runtime/Microsoft.UI.Xaml.Media.Imaging/SvgImageSource/SvgContext.h"
#include <windows.graphics.interop.h>
#include <winrt/Microsoft.Graphics.DirectX.h>
#include <winrt/Microsoft.UI.Composition.Interop.h>

namespace mux::runtime
{
    using namespace winrt;

    // The same pair of contours describes the background and the open
    // center of the border on both the compositor and the bitmap target.
    static com_ptr<ID2D1PathGeometry> path(ID2D1Factory* factory, Surface::Fill const& fill)
    {
        com_ptr<ID2D1PathGeometry> result;
        check_hresult(factory->CreatePathGeometry(result.put()));
        com_ptr<ID2D1GeometrySink> sink;
        check_hresult(result->Open(sink.put()));
        sink->SetFillMode(D2D1_FILL_MODE_ALTERNATE);
        auto contour = [&](bool inner)
        {
            auto const& t = fill.thickness;
            auto const& c = fill.corners;
            float x = inner ? float(t.Left) : 0, y = inner ? float(t.Top) : 0;
            float right = fill.bounds.Width - (inner ? float(t.Right) : 0);
            float bottom = fill.bounds.Height - (inner ? float(t.Bottom) : 0);
            if (right <= x || bottom <= y) return;
            auto radius = [&](double value, double thickness)
            {
                return value <= 0 ? 0.f : float(std::max(0., value + (inner ? -.5 : .5) * thickness));
            };
            auto tl = D2D1::SizeF(radius(c.TopLeft, t.Left), radius(c.TopLeft, t.Top));
            auto tr = D2D1::SizeF(radius(c.TopRight, t.Right), radius(c.TopRight, t.Top));
            auto br = D2D1::SizeF(radius(c.BottomRight, t.Right), radius(c.BottomRight, t.Bottom));
            auto bl = D2D1::SizeF(radius(c.BottomLeft, t.Left), radius(c.BottomLeft, t.Bottom));
            auto constrain = [](float length, float& first, float& second)
            {
                if (first + second > length)
                {
                    first *= length / (first + second);
                    second = length - first;
                }
            };
            constrain(right - x, tl.width, tr.width);
            constrain(right - x, bl.width, br.width);
            constrain(bottom - y, tl.height, bl.height);
            constrain(bottom - y, tr.height, br.height);
            auto arc = [&](D2D1_POINT_2F to, D2D1_SIZE_F size)
            {
                if (size.width && size.height)
                    sink->AddArc(D2D1::ArcSegment(to, size, 0, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
                else sink->AddLine(to);
            };
            sink->BeginFigure({ x + tl.width, y }, D2D1_FIGURE_BEGIN_FILLED);
            sink->AddLine({ right - tr.width, y });
            arc({ right, y + tr.height }, tr);
            sink->AddLine({ right, bottom - br.height });
            arc({ right - br.width, bottom }, br);
            sink->AddLine({ x + bl.width, bottom });
            arc({ x, bottom - bl.height }, bl);
            sink->AddLine({ x, y + tl.height });
            arc({ x + tl.width, y }, tl);
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        };
        if (fill.layer != Surface::Layer::Inner) contour(false);
        if (fill.layer != Surface::Layer::Outer) contour(true);
        check_hresult(sink->Close());
        return result;
    }

    struct GeometrySource : implements<GeometrySource, winrt::Windows::Graphics::IGeometrySource2D,
        ::ABI::Windows::Graphics::IGeometrySource2DInterop>
    {
        explicit GeometrySource(com_ptr<ID2D1PathGeometry> value) : geometry(std::move(value)) {}
        HRESULT __stdcall GetGeometry(ID2D1Geometry** result) noexcept final
        {
            if (!result) return E_POINTER;
            *result = geometry.get();
            (*result)->AddRef();
            return S_OK;
        }
        HRESULT __stdcall TryGetGeometryUsingFactory(ID2D1Factory*, ID2D1Geometry** result) noexcept final
        {
            if (result) *result = nullptr;
            return E_NOTIMPL;
        }
        com_ptr<ID2D1PathGeometry> geometry;
    };

    struct GeometryFactory
    {
        com_ptr<ID2D1Factory> instance;
        GeometryFactory() { check_hresult(D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, instance.put())); }
    };

    void Surface::compose(Fill const& fill)
    {
        using namespace winrt::Microsoft::UI::Composition;
        using Spread = xaml::Media::GradientSpreadMethod;
        auto compositor = container.Compositor();
        CompositionBrush brush{ nullptr };
        if (fill.composition)
        {
            brush = fill.composition;
            if (fill.draw)
            {
                // Preserve the glyph or path coverage while the source remains live on the compositor.
                auto coverage = fill;
                coverage.color = { 255, 255, 255, 255 };
                auto mask = compositor.CreateMaskBrush();
                mask.Source(brush);
                mask.Mask(drawing_brush(coverage));
                brush = mask;
            }
        }
        else if (fill.draw || fill.image) brush = drawing_brush(fill);
        else if (fill.stops.empty()) brush = compositor.CreateColorBrush(fill.color);
        else
        {
            CompositionGradientBrush gradient{ nullptr };
            if (fill.radii.X > 0)
            {
                auto radial = compositor.CreateRadialGradientBrush();
                radial.MappingMode(CompositionMappingMode::Absolute);
                radial.EllipseCenter({ fill.start.X, fill.start.Y });
                radial.EllipseRadius({ fill.radii.X, fill.radii.Y });
                radial.GradientOriginOffset({ fill.end.X - fill.start.X, fill.end.Y - fill.start.Y });
                gradient = radial;
            }
            else
            {
                auto linear = compositor.CreateLinearGradientBrush();
                linear.MappingMode(CompositionMappingMode::Absolute);
                linear.StartPoint({ fill.start.X, fill.start.Y });
                linear.EndPoint({ fill.end.X, fill.end.Y });
                if (fill.animated)
                {
                    for (auto name : { L"Offset", L"RotationAngleInDegrees", L"Scale", L"CenterPoint", L"TransformMatrix" })
                    {
                        auto binding = compositor.CreateExpressionAnimation(hstring(std::wstring(L"source.") + name));
                        binding.SetReferenceParameter(L"source", fill.animated);
                        linear.StartAnimation(name, binding);
                    }
                }
                gradient = linear;
            }
            gradient.InterpolationSpace(fill.interpolation);
            gradient.ExtendMode(fill.spread == Spread::Repeat ? CompositionGradientExtendMode::Wrap :
                fill.spread == Spread::Reflect ? CompositionGradientExtendMode::Mirror : CompositionGradientExtendMode::Clamp);
            for (auto const& stop : fill.stops)
                gradient.ColorStops().Append(compositor.CreateColorGradientStop(stop.offset, stop.color));
            brush = gradient;
        }
        CompositionPathGeometry geometry{ nullptr };
        if (fill.layer != Layer::Outer || fill.rounded())
        {
            if (!geometryFactory) geometryFactory = std::make_shared<GeometryFactory>();
            auto source = make<GeometrySource>(path(geometryFactory->instance.get(), fill));
            geometry = compositor.CreatePathGeometry(CompositionPath(source));
        }
        winrt::Microsoft::UI::Composition::Visual visual{ nullptr };
        if (!geometry || fill.composition)
        {
            // Live XAML effects require a SpriteVisual. Keep the original shape as its clip.
            auto sprite = compositor.CreateSpriteVisual();
            sprite.Brush(brush);
            if (geometry) sprite.Clip(compositor.CreateGeometricClip(geometry));
            visual = sprite;
        }
        else
        {
            auto sprite = compositor.CreateSpriteShape(geometry);
            sprite.FillBrush(brush);
            auto shape = compositor.CreateShapeVisual();
            shape.Shapes().Append(sprite);
            visual = shape;
        }
        auto const& r = fill.bounds;
        if (fill.composition) visual.Opacity(fill.compositionOpacity);
        visual.Offset({ r.X - originX, r.Y - originY, 0 });
        visual.Size({ r.Width, r.Height });
        container.Children().InsertAtTop(visual);
    }

    static D2D1_COLOR_F rgba(Surface::Color c)
    {
        return D2D1::ColorF(c.R / 255.f, c.G / 255.f, c.B / 255.f, c.A / 255.f);
    }

    static void paint_fill(ID2D1DeviceContext* context, com_ptr<ID2D1SolidColorBrush> const& brush, Surface::Fill const& fill)
    {
        com_ptr<ID2D1LinearGradientBrush> gradient;
        com_ptr<ID2D1RadialGradientBrush> radial;
        ID2D1Brush* paint = brush.get();
        auto image = fill.image ? fill.image(context) : com_ptr<ID2D1Brush>{};
        if (image) paint = image.get();
        else if (fill.stops.empty()) brush->SetColor(rgba(fill.color));
        else
        {
            using Spread = xaml::Media::GradientSpreadMethod;
            auto extend = fill.spread == Spread::Repeat ? D2D1_EXTEND_MODE_WRAP :
                fill.spread == Spread::Reflect ? D2D1_EXTEND_MODE_MIRROR : D2D1_EXTEND_MODE_CLAMP;
            std::vector<D2D1_GRADIENT_STOP> stops;
            for (auto& stop : fill.stops) stops.push_back({ stop.offset, rgba(stop.color) });
            com_ptr<ID2D1GradientStopCollection> colors;
            check_hresult(context->CreateGradientStopCollection(stops.data(), UINT32(stops.size()),
                fill.interpolation == winrt::Microsoft::UI::Composition::CompositionColorSpace::RgbLinear ?
                    D2D1_GAMMA_1_0 : D2D1_GAMMA_2_2, extend, colors.put()));
            if (fill.radii.X > 0)
            {
                auto ellipse = D2D1::RadialGradientBrushProperties({ fill.start.X, fill.start.Y },
                    { fill.end.X - fill.start.X, fill.end.Y - fill.start.Y }, fill.radii.X, fill.radii.Y);
                check_hresult(context->CreateRadialGradientBrush(ellipse, colors.get(), radial.put()));
                paint = radial.get();
            }
            else
            {
                auto ends = D2D1::LinearGradientBrushProperties({ fill.start.X, fill.start.Y }, { fill.end.X, fill.end.Y });
                check_hresult(context->CreateLinearGradientBrush(ends, colors.get(), gradient.put()));
                paint = gradient.get();
            }
        }
        if (fill.draw) fill.draw(context, paint);
        else if (fill.layer == Surface::Layer::Outer && !fill.rounded())
            context->FillRectangle(D2D1::RectF(0, 0, fill.bounds.Width, fill.bounds.Height), paint);
        else
        {
            com_ptr<ID2D1Factory> factory;
            context->GetFactory(factory.put());
            context->FillGeometry(path(factory.get(), fill).get(), paint);
        }
    }

    // Only the Direct2D device is shared. Each draw has its own context, target and readback.
    struct DrawingDevice
    {
        com_ptr<ID2D1Device> device;

        DrawingDevice()
        {
            com_ptr<ID3D11Device> d3d;
            auto create = [&](D3D_DRIVER_TYPE driver)
            {
                return D3D11CreateDevice(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                    nullptr, 0, D3D11_SDK_VERSION, d3d.put(), nullptr, nullptr);
            };
            if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE))) check_hresult(create(D3D_DRIVER_TYPE_WARP));
            auto dxgi = d3d.as<IDXGIDevice>();
            check_hresult(D2D1CreateDevice(dxgi.get(), nullptr, device.put()));
        }

        void draw(Surface& frame)
        {
            com_ptr<ID2D1DeviceContext> context;
            check_hresult(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, context.put()));
            auto size = D2D1::SizeU(frame.width, frame.height);
            auto format = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
            auto bitmap = [&](D2D1_BITMAP_OPTIONS flags)
            {
                com_ptr<ID2D1Bitmap1> value;
                auto properties = D2D1::BitmapProperties1(flags, format);
                check_hresult(context->CreateBitmap(size, nullptr, 0, &properties, value.put()));
                return value;
            };
            auto target = bitmap(D2D1_BITMAP_OPTIONS_TARGET);
            context->SetTarget(target.get());
            context->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
            com_ptr<ID2D1SolidColorBrush> brush;
            check_hresult(context->CreateSolidColorBrush(D2D1::ColorF(0u), brush.put()));
            context->BeginDraw();
            context->Clear();
            for (auto const& fill : frame.fills)
            {
                auto r = fill.bounds;
                auto viewport = Affine::Translation(-frame.originX, -frame.originY) *
                    Affine::Scale(float(frame.scale), float(frame.scaleY));
                if (auto clip = fill.clip)
                {
                    context->SetTransform(viewport);
                    context->PushAxisAlignedClip(D2D1::RectF(clip->X, clip->Y, clip->X + clip->Width,
                        clip->Y + clip->Height), D2D1_ANTIALIAS_MODE_ALIASED);
                }
                auto transform = Affine::Translation(r.X, r.Y) * fill.transform * viewport;
                context->SetTransform(transform);
                context->SetAntialiasMode(fill.rounded() ? D2D1_ANTIALIAS_MODE_PER_PRIMITIVE : D2D1_ANTIALIAS_MODE_ALIASED);
                paint_fill(context.get(), brush, fill);
                if (fill.clip) context->PopAxisAlignedClip();
            }
            check_hresult(context->EndDraw());
            auto copy = bitmap(D2D1_BITMAP_OPTIONS_CPU_READ | D2D1_BITMAP_OPTIONS_CANNOT_DRAW);
            check_hresult(copy->CopyFromBitmap(nullptr, target.get(), nullptr));
            D2D1_MAPPED_RECT mapped{};
            check_hresult(copy->Map(D2D1_MAP_OPTIONS_READ, &mapped));
            for (int y = 0; y < frame.height; ++y)
            {
                std::memcpy(frame.pixels.data() + size_t(y) * frame.width,
                    mapped.bits + size_t(y) * mapped.pitch, size_t(frame.width) * sizeof(uint32_t));
            }
            check_hresult(copy->Unmap());
        }
    };

    static thread_local std::weak_ptr<DrawingDevice> sharedDevice;

    com_ptr<ID2D1DeviceContext> drawing_context(Surface& surface)
    {
        surface.ensure_device();
        com_ptr<ID2D1DeviceContext> context;
        check_hresult(surface.device->device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, context.put()));
        return context;
    }

    void Surface::ensure_device()
    {
        if (device && device->device) return;
        graphics = nullptr;
        device = sharedDevice.lock();
        if (!device || !device->device)
        {
            device = std::make_shared<DrawingDevice>();
            sharedDevice = device;
        }
    }

    winrt::Microsoft::UI::Composition::CompositionBrush Surface::drawing_brush(Fill const& fill)
    {
        using namespace winrt::Microsoft::UI::Composition;
        using namespace winrt::Microsoft::Graphics::DirectX;
        ensure_device();
        auto compositor = container.Compositor();
        if (!graphics || graphics.Compositor() != compositor)
        {
            ICompositionGraphicsDevice value{ nullptr };
            check_hresult(compositor.as<ICompositorInterop>()->CreateGraphicsDevice(device->device.get(), &value));
            graphics = value.as<CompositionGraphicsDevice>();
        }
        auto size = Size{ float(std::ceil(fill.bounds.Width * scale)), float(std::ceil(fill.bounds.Height * scaleY)) };
        auto surface = graphics.CreateDrawingSurface(size, DirectXPixelFormat::B8G8R8A8UIntNormalized, DirectXAlphaMode::Premultiplied);
        auto target = surface.as<ICompositionDrawingSurfaceInterop>();
        com_ptr<ID2D1DeviceContext> context;
        POINT offset{};
        check_hresult(target->BeginDraw(nullptr, __uuidof(ID2D1DeviceContext), context.put_void(), &offset));
        try
        {
            context->Clear();
            context->SetTransform(Affine::Scale(float(scale), float(scaleY)) *
                Affine::Translation(float(offset.x), float(offset.y)));
            com_ptr<ID2D1SolidColorBrush> brush;
            check_hresult(context->CreateSolidColorBrush(D2D1::ColorF(0u), brush.put()));
            paint_fill(context.get(), brush, fill);
        }
        catch (...)
        {
            target->EndDraw();
            throw;
        }
        check_hresult(target->EndDraw());
        auto result = compositor.CreateSurfaceBrush(surface);
        result.Stretch(CompositionStretch::Fill);
        return result;
    }

    void Surface::discard_device()
    {
        graphics = nullptr;
        if (device) device->device = nullptr;
        device.reset();
        xaml::Media::implementation::CompositionTarget::surface_lost();
    }

    void Surface::rasterize()
    {
        pixels.resize(size_t(width) * height);
        if (pixels.empty()) return;
        for (int attempt = 0; ; ++attempt)
        {
            ensure_device();
            try
            {
                device->draw(*this);
                return;
            }
            catch (hresult_error const& error)
            {
                auto code = error.code();
                if (code != D2DERR_RECREATE_TARGET && code != DXGI_ERROR_DEVICE_REMOVED &&
                    code != DXGI_ERROR_DEVICE_RESET && code != DXGI_ERROR_DEVICE_HUNG) throw;
                discard_device();
                // Replay the commands once without reentering layout, binding or event handlers.
                if (attempt) throw;
            }
        }
    }
}
