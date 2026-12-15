// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Printing/PrintDocument/PrintPage.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include <d3d11.h>
#include <d2d1effects.h>

#pragma comment(lib, "dxguid.lib")

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    namespace
    {
        using mux::runtime::Affine;
        using mux::runtime::Surface;
        using Node = Xaml::implementation::UIElement;
        namespace xaml = winrt::Microsoft::UI::Xaml;

        // Keep the vector contours and brushes in sync with WinRT/DrawingDevice.cpp.
        // Text and images already carry the renderer's own draw callback.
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

        static D2D1_COLOR_F rgba(Surface::Color c)
        {
            return D2D1::ColorF(c.R / 255.f, c.G / 255.f, c.B / 255.f, c.A / 255.f);
        }

        static void paint_fill(ID2D1DeviceContext* context, com_ptr<ID2D1SolidColorBrush> const& brush, Surface::Fill const& fill)
        {
            com_ptr<ID2D1LinearGradientBrush> gradient;
            ID2D1Brush* paint = brush.get();
            if (fill.stops.empty()) brush->SetColor(rgba(fill.color));
            else
            {
                using Spread = xaml::Media::GradientSpreadMethod;
                auto extend = fill.spread == Spread::Repeat ? D2D1_EXTEND_MODE_WRAP :
                    fill.spread == Spread::Reflect ? D2D1_EXTEND_MODE_MIRROR : D2D1_EXTEND_MODE_CLAMP;
                std::vector<D2D1_GRADIENT_STOP> stops;
                for (auto& stop : fill.stops) stops.push_back({ stop.offset, rgba(stop.color) });
                com_ptr<ID2D1GradientStopCollection> colors;
                check_hresult(context->CreateGradientStopCollection(stops.data(), UINT32(stops.size()),
                    D2D1_GAMMA_2_2, extend, colors.put()));
                auto ends = D2D1::LinearGradientBrushProperties({ fill.start.X, fill.start.Y }, { fill.end.X, fill.end.Y });
                check_hresult(context->CreateLinearGradientBrush(ends, colors.get(), gradient.put()));
                paint = gradient.get();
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

        com_ptr<ID2D1DeviceContext> create_context(ID2D1Device* device)
        {
            com_ptr<ID2D1DeviceContext> context;
            check_hresult(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, context.put()));
            return context;
        }
    }

    PrintPage::PrintPage(Xaml::UIElement const& visual, Size pageSize) : m_size(pageSize)
    {
        // Detached visuals need a live root for inherited styles, templates and layout.
        // An existing visual must stay with its original parent throughout printing.
        auto& node = Node::node(visual);
        std::optional<mux::runtime::Host> root;
        if (!visual.XamlRoot())
        {
            root.emplace(pageSize);
            root->rendering = true;
            root->content(visual);
            for (int pass = 0; root->dirty; ++pass)
            {
                if (pass == 16) throw hresult_error(E_FAIL, L"Print layout did not converge");
                root->dirty = false;
                visual.Measure(pageSize);
                visual.Arrange({ 0, 0, pageSize.Width, pageSize.Height });
            }
        }
        else visual.UpdateLayout();

        // Strip the ancestors' transforms and the root visual's layout offset only.
        if (auto parent = node.visual_parent())
        {
            m_viewport = Node::node(parent).world_transform();
            if (!m_viewport.Invert()) throw hresult_invalid_argument();
        }
        auto offset = node.ActualOffset();
        m_viewport = m_viewport * Affine::Translation(-offset.x, -offset.y);
        node.draw(m_frame, 1);
        if (auto host = node.host())
        {
            auto overlays = host->overlays;
            for (auto const& layer : overlays)
            {
                for (Xaml::UIElement target = layer.flyout.Target(); target; target = Node::node(target).visual_parent())
                {
                    if (target != visual) continue;
                    if (root) layer.draw(m_frame, pageSize);
                    else if (layer.presenter.XamlRoot() == visual.XamlRoot()) Node::node(layer.presenter).draw(m_frame, 1);
                    break;
                }
            }
        }
    }

    com_ptr<ID2D1Device> PrintPage::create_device()
    {
        com_ptr<ID3D11Device> d3d;
        check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            nullptr, 0, D3D11_SDK_VERSION, d3d.put(), nullptr, nullptr));
        com_ptr<ID2D1Device> device;
        D2D1_CREATION_PROPERTIES properties{ D2D1_THREADING_MODE_MULTI_THREADED,
            D2D1_DEBUG_LEVEL_NONE, D2D1_DEVICE_CONTEXT_OPTIONS_NONE };
        check_hresult(D2D1CreateDevice(d3d.as<IDXGIDevice>().get(), &properties, device.put()));
        return device;
    }

    com_ptr<ID2D1CommandList> PrintPage::record(ID2D1Device* device) const
    {
        auto context = create_context(device);
        com_ptr<ID2D1CommandList> commands;
        check_hresult(context->CreateCommandList(commands.put()));
        context->SetTarget(commands.get());
        com_ptr<ID2D1SolidColorBrush> brush;
        check_hresult(context->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), brush.put()));
        auto page = D2D1::RectF(0, 0, m_size.Width, m_size.Height);
        context->BeginDraw();
        context->PushAxisAlignedClip(page, D2D1_ANTIALIAS_MODE_ALIASED);
        context->FillRectangle(page, brush.get());
        for (auto const& fill : m_frame.fills)
        {
            if (auto clip = fill.clip)
            {
                context->SetTransform(m_viewport);
                context->PushAxisAlignedClip(D2D1::RectF(clip->X, clip->Y,
                    clip->X + clip->Width, clip->Y + clip->Height), D2D1_ANTIALIAS_MODE_ALIASED);
            }
            context->SetTransform(Affine::Translation(fill.bounds.X, fill.bounds.Y) * fill.transform * m_viewport);
            paint_fill(context.get(), brush, fill);
            if (fill.clip) context->PopAxisAlignedClip();
        }
        context->PopAxisAlignedClip();
        check_hresult(context->EndDraw());
        context->SetTarget(nullptr);
        check_hresult(commands->Close());
        return commands;
    }

    com_ptr<IDXGISurface> PrintPage::preview(com_ptr<ID2D1Device>& device, Size pixels) const
    {
        for (int attempt = 0; ; ++attempt)
        {
            if (!device) device = create_device();
            try
            {
                auto commands = record(device.get());
                auto context = create_context(device.get());
                auto dimension = [&](float length)
                {
                    if (!(length >= 1 && length <= context->GetMaximumBitmapSize())) throw hresult_invalid_argument();
                    return static_cast<uint32_t>(length);
                };
                auto size = D2D1::SizeU(dimension(pixels.Width), dimension(pixels.Height));
                auto format = D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED);
                auto properties = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET, format);
                com_ptr<ID2D1Bitmap1> bitmap;
                check_hresult(context->CreateBitmap(size, nullptr, 0, &properties, bitmap.put()));
                com_ptr<ID2D1Effect> scale;
                check_hresult(context->CreateEffect(CLSID_D2D1Scale, scale.put()));
                scale->SetInput(0, commands.get());
                check_hresult(scale->SetValue(D2D1_SCALE_PROP_SCALE,
                    D2D1::Vector2F(size.width / m_size.Width, size.height / m_size.Height)));
                check_hresult(scale->SetValue(D2D1_SCALE_PROP_INTERPOLATION_MODE,
                    D2D1_SCALE_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC));
                context->SetTarget(bitmap.get());
                context->BeginDraw();
                context->Clear(D2D1::ColorF(D2D1::ColorF::White));
                context->DrawImage(scale.get());
                check_hresult(context->EndDraw());
                context->SetTarget(nullptr);
                com_ptr<IDXGISurface> surface;
                check_hresult(bitmap->GetSurface(surface.put()));
                if (!surface) throw hresult_no_interface();
                return surface;
            }
            catch (hresult_error const& error)
            {
                auto code = error.code();
                if (code != D2DERR_RECREATE_TARGET && code != DXGI_ERROR_DEVICE_REMOVED &&
                    code != DXGI_ERROR_DEVICE_RESET && code != DXGI_ERROR_DEVICE_HUNG) throw;
                device = nullptr;
                // Retry a lost preview device once without repeating XAML or user callbacks.
                if (attempt) throw;
            }
        }
    }
}
