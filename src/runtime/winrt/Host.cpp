// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ImageBrush/ImageBrush.h"
#include "runtime/Microsoft.UI.Xaml.Media/LinearGradientBrush/LinearGradientBrush.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyManager/AccessKeys.h"
#include "runtime/Microsoft.UI.Xaml.Shapes/Shape/Shape.h"
#include "runtime/Microsoft.UI.Xaml.Documents/Glyphs/Glyphs.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Markup/XamlBindingHelper/Rendering.h"
#include "runtime/Microsoft.UI.Xaml.Media/XamlCompositionBrushBase/XamlCompositionBrushBase.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"
#include "runtime/Microsoft.UI.Xaml/XamlRootChangedEventArgs/XamlRootChangedEventArgs.h"

namespace mux::runtime
{
    using namespace winrt;
    using Root = xaml::implementation::XamlRoot;
    using Node = xaml::implementation::UIElement;

    void Surface::fill(Rect const& r, xaml::Media::Brush const& brush, double alpha)
    {
        shape({ r }, brush, alpha);
    }

    void Surface::shape(Fill fill, xaml::Media::Brush const& brush, double alpha)
    {
        auto r = fill.bounds;
        if (!brush || r.Width <= 0 || r.Height <= 0) return;
        auto opacity = brush.Opacity() * alpha;
        auto tint = [&](Color c)
        {
            c.A = uint8_t(std::clamp(std::round(c.A * opacity), 0., 255.));
            return c;
        };
        using Space = winrt::Microsoft::UI::Composition::CompositionColorSpace;
        auto gradient = [&](auto const& value)
        {
            auto stops = value.GradientStops();
            if (!stops || !stops.Size()) return false;
            for (auto const& stop : stops)
                fill.stops.push_back({ float(stop.Offset()), tint(stop.Color()) });
            std::stable_sort(fill.stops.begin(), fill.stops.end(), [](auto const& a, auto const& b) { return a.offset < b.offset; });
            fill.spread = value.SpreadMethod();
            return true;
        };
        auto endpoint = [&](Point point, xaml::Media::BrushMappingMode mode)
        {
            if (mode == xaml::Media::BrushMappingMode::Absolute)
                point = { point.X / r.Width, point.Y / r.Height };
            if (auto relative = brush.RelativeTransform()) point = relative.TransformPoint(point);
            point = { point.X * r.Width, point.Y * r.Height };
            if (auto transform = brush.Transform()) point = transform.TransformPoint(point);
            return point;
        };
        if (auto solid = brush.try_as<xaml::Media::SolidColorBrush>()) fill.color = tint(solid.Color());
        else if (auto image = brush.try_as<xaml::Media::ImageBrush>())
        {
            fill.image = get_self<xaml::Media::implementation::ImageBrush>(image)->paint(r, opacity);
            if (!fill.image) return;
        }
        else if (auto radial = brush.try_as<xaml::Media::RadialGradientBrush>())
        {
            if (!gradient(radial)) return;
            auto mode = radial.MappingMode();
            auto center = radial.Center();
            fill.start = endpoint(center, mode);
            fill.end = endpoint(radial.GradientOrigin(), mode);
            auto x = endpoint({ center.X + float(radial.RadiusX()), center.Y }, mode);
            auto y = endpoint({ center.X, center.Y + float(radial.RadiusY()) }, mode);
            fill.radii = { std::hypot(x.X - fill.start.X, x.Y - fill.start.Y),
                std::hypot(y.X - fill.start.X, y.Y - fill.start.Y) };
            fill.interpolation = radial.InterpolationSpace();
            if (!(fill.radii.X > 0 && fill.radii.Y > 0)) fill.stops = { fill.stops.back() };
        }
        else if (auto composition = brush.try_as<xaml::Media::XamlCompositionBrushBase>())
        {
            if (container)
            {
                auto source = get_self<xaml::Media::implementation::XamlCompositionBrushBase>(composition)->CompositionBrush();
                if (source && source.Compositor() == container.Compositor())
                {
                    fill.composition = source;
                    fill.compositionOpacity = float(std::clamp(opacity, 0., 1.));
                }
            }
            if (!fill.composition) fill.color = tint(composition.FallbackColor());
        }
        else if (auto linear = brush.try_as<xaml::Media::LinearGradientBrush>())
        {
            if (!gradient(linear)) return;
            fill.start = endpoint(linear.StartPoint(), linear.MappingMode());
            fill.end = endpoint(linear.EndPoint(), linear.MappingMode());
            auto impl = get_self<xaml::Media::implementation::LinearGradientBrush>(linear);
            if (container && !fill.draw && impl->backing)
                fill.animated = impl->backing;
            else
            {
                auto center = linear.CenterPoint();
                auto scale = linear.Scale();
                auto offset = linear.Translation();
                auto matrix = linear.TransformMatrix();
                auto transform = Affine::Scale(scale.x, scale.y, { center.x, center.y }) *
                    Affine::Rotation(float(linear.Rotation()), { center.x, center.y }) *
                    Affine::Translation(offset.x, offset.y) *
                    Affine{ matrix.m11, matrix.m12, matrix.m21, matrix.m22, matrix.m31, matrix.m32 };
                auto project = [&](Point p) {
                    auto local = transform.TransformPoint({ p.X, p.Y });
                    return Point{ local.x, local.y };
                };
                fill.start = project(fill.start);
                fill.end = project(fill.end);
            }
            if (linear.ColorInterpolationMode() == xaml::Media::ColorInterpolationMode::ScRgbLinearInterpolation)
                fill.interpolation = Space::RgbLinear;
            if (fill.start == fill.end) fill.stops = { fill.stops.back() };
        }
        else return;
        if (fill.stops.size() == 1)
        {
            fill.color = fill.stops.front().color;
            fill.stops.clear();
        }
        submit(std::move(fill));
    }

    void Surface::submit(Fill fill)
    {
        if (container) compose(fill);
        else
        {
            fill.transform = transform;
            fill.clip = clip;
            fills.push_back(std::move(fill));
        }
    }

    void Surface::box(Rect const& r, xaml::Media::Brush const& bg, xaml::Media::Brush const& border,
        xaml::Thickness const& t, double alpha, xaml::CornerRadius const& corners, xaml::Controls::BackgroundSizing sizing)
    {
        bool inset = t.Left || t.Top || t.Bottom || t.Right;
        auto layer = inset && sizing == xaml::Controls::BackgroundSizing::InnerBorderEdge ? Layer::Inner : Layer::Outer;
        shape({ r, {}, t, corners, layer }, bg, alpha);
        if (inset) shape({ r, {}, t, corners, Layer::Border }, border, alpha);
    }

    Host::Host(Size size, HWND handle, double scale) : window(handle), root(make<Root>())
    {
        resize(size, scale);
        get_self<Root>(root)->host = this;
        if (window) automation = attach_automation(window, root);
    }

    Host::~Host()
    {
        try { close(); }
        catch (...) { detach_automation(automation); if (root) get_self<Root>(root)->host = nullptr; }
    }

    void Host::close()
    {
        if (!root || closing) return;
        closing = true;
        requestFrame = {};
        popups::close(*this);
        access::close(root);
        detach_automation(automation);
        content(nullptr);
        if (composition) composition.Children().RemoveAll();
        composition = nullptr;
        get_self<Root>(root)->island = nullptr;
        connection.reset();
        pointers.clear();
        get_self<Root>(root)->host = nullptr;
        root = nullptr;
        frame = {};
        window = nullptr;
        dirty = false;
    }

    void Host::content(Visual const& next)
    {
        if (!root) throw hresult_error(RO_E_CLOSED);
        auto pin = root;
        auto state = get_self<Root>(pin);
        auto old = state->content;
        if (old == next) return;
        if (next && (next.XamlRoot() || Node::node(next).association.get())) throw hresult_invalid_argument();
        state->content = nullptr;
        if (old) Node::node(old).connect(nullptr);
        if (!root || state->content || (closing && next)) return;
        state->content = next;
        if (next) Node::node(next).connect(root);
        if (!root || state->content != next) return;
        invalidate();
        if (!closing) state->changed(pin, make<xaml::implementation::XamlRootChangedEventArgs>());
    }

    void Host::resize(Size size, double scale)
    {
        if (!root) throw hresult_error(RO_E_CLOSED);
        if (!(scale > 0 && size.Width >= 0 && size.Height >= 0 &&
            size.Width * scale <= 16384 && size.Height * scale <= 16384)) throw hresult_invalid_argument();
        auto state = get_self<Root>(root);
        state->size = size;
        state->scale = scale;
        invalidate();
        state->changed(root, make<xaml::implementation::XamlRootChangedEventArgs>());
    }

    void Host::invalidate()
    {
        dirty = true;
        if (rendering || closing) return;
        if (requestFrame) requestFrame();
        else if (window) InvalidateRect(window, nullptr, FALSE);
    }

    void Host::render()
    {
        if (!root || rendering) return;
        rendering = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ rendering };
        for (int pass = 0; dirty && root; ++pass)
        {
            if (pass == 16) throw hresult_error(E_FAIL, L"Layout did not converge");
            dirty = false;
            auto size = root.Size();
            frame.scaleY = frame.scale = root.RasterizationScale();
            frame.width = int(std::ceil(size.Width * frame.scale));
            frame.height = int(std::ceil(size.Height * frame.scale));
            frame.container = composition;
            if (composition) composition.Children().RemoveAll();
            else frame.fills.clear();
            // The host lays out WindowChrome as well as its public XamlRoot.Content.
            if (auto visual = get_self<Root>(root)->content)
            {
                visual.Measure(size);
                if (!root || get_self<Root>(root)->content != visual) continue;
                visual.Arrange({ 0, 0, size.Width, size.Height });
                if (root && get_self<Root>(root)->content == visual) Node::node(visual).draw(frame, 1);
            }
            if (root && !dirty) popups::draw(*this, size);
            if (root && !dirty && !overlays.empty())
            {
                auto snapshot = overlays;
                for (auto& layer : snapshot)
                    if (root && layer.presenter.XamlRoot() == root) layer.draw(frame, size);
            }
            if (root && !dirty) access::draw(root, frame);
            if (root && !dirty && !entering.empty())
            {
                for (auto const& weak : std::exchange(entering, {}))
                {
                    if (!root) break;
                    if (auto item = weak.get(); item && item.XamlRoot() == root)
                        Node::node(item).loaded(true, false);
                }
            }
            if (root && !composition && !dirty) frame.rasterize();
        }
        if (window && !frame.pixels.empty())
        {
            BITMAPINFO info{};
            info.bmiHeader = { sizeof(BITMAPINFOHEADER), frame.width, -frame.height, 1, 32, BI_RGB };
            auto dc = GetDC(window);
            StretchDIBits(dc, 0, 0, frame.width, frame.height, 0, 0, frame.width, frame.height,
                frame.pixels.data(), &info, DIB_RGB_COLORS, SRCCOPY);
            ReleaseDC(window, dc);
        }
    }

    bool Host::message(UINT msg, WPARAM w, LPARAM l)
    {
        if (!root) return false;
        auto scale = root.RasterizationScale();
        float x = float(short(LOWORD(l)) / scale), y = float(short(HIWORD(l)) / scale);
        switch (msg)
        {
        case WM_PAINT: render(); ValidateRect(window, nullptr); break;
        case WM_SIZE: resize({ float(LOWORD(l) / scale), float(HIWORD(l) / scale) }, scale); break;
        case WM_SYSKEYDOWN: case WM_SYSKEYUP:
        {
            winrt::Windows::UI::Core::CorePhysicalKeyStatus status{};
            status.IsMenuKeyDown = (l & (1u << 29)) != 0;
            return key(Key(w), msg == WM_SYSKEYDOWN, status);
        }
        case WM_KEYDOWN: case WM_KEYUP: key(Key(w), msg == WM_KEYDOWN); break;
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: pointer(PointerAction::Down, x, y); break;
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: case WM_RBUTTONUP:
        {
            auto down = msg != WM_RBUTTONUP;
            auto action = down ? PointerAction::Down : PointerAction::Up;
            pointer(action, { pointer_point(1, input::PointerDeviceType::Mouse, { x, y }, down, action, 0, true) });
            break;
        }
        case WM_CONTEXTMENU:
            if (l == -1) return context(focused.get());
            return false;
        case WM_LBUTTONUP: pointer(PointerAction::Up, x, y); break;
        case WM_MOUSEWHEEL:
        {
            POINT point{ short(LOWORD(l)), short(HIWORD(l)) };
            if (window) ScreenToClient(window, &point);
            pointer(PointerAction::Wheel, float(point.x / scale), float(point.y / scale), short(HIWORD(w)));
            break;
        }
        case WM_MOUSEMOVE: pointer(PointerAction::Move, x, y); break;
        case WM_CAPTURECHANGED: pointer(PointerAction::Lost, x, y); break;
        case WM_KILLFOCUS: access::close(root); focus(nullptr, xaml::FocusState::Unfocused); break;
        case WM_DESTROY: close(); break;
        default: return false;
        }
        return true;
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    static void draw_shadow(UIElement& node, mux::runtime::Surface& surface, double opacity)
    {
        if (!node.Shadow().try_as<Media::ThemeShadow>()) return;
        // Keep the elevation thresholds and light/dark opacities of DropShadowRecipe.
        auto elevation = std::min(64.f, node.Translation().z * .5f);
        if (elevation < 2) return;
        auto element = node.self().try_as<Xaml::FrameworkElement>();
        bool dark = element && element.ActualTheme() == ElementTheme::Dark;
        auto layer = [&](float blur, float offset, float alpha)
        {
            if (surface.container)
            {
                auto compositor = surface.container.Compositor();
                auto caster = compositor.CreateLayerVisual();
                caster.Size(node.ActualSize());
                auto shadow = compositor.CreateDropShadow();
                shadow.SourcePolicy(UI::Composition::CompositionDropShadowSourcePolicy::InheritFromVisualContent);
                shadow.BlurRadius(blur);
                shadow.Opacity(alpha);
                shadow.Offset({ 0, offset, 0 });
                caster.Shadow(shadow);
                surface.container.Children().InsertAtTop(caster);
                surface.container = caster;
            }
            else
            {
                // The software surface has no composition graph. Accumulate
                // translucent contours in the element's local coordinates.
                auto size = node.ActualSize();
                auto steps = std::clamp(int(std::ceil(blur)), 2, 16);
                for (int i = 1; i <= steps; ++i)
                {
                    float edge = blur * i / steps;
                    auto shade = uint8_t(std::round(255 * alpha * opacity / steps));
                    surface.submit({ { -edge, offset - edge, size.x + edge * 2, size.y + edge * 2 },
                        { shade, 0, 0, 0 }, {}, { edge, edge, edge, edge } });
                }
            }
        };
        if (elevation > 16) layer(elevation / 3, 2, dark ? .37f : .15f);
        auto directional = elevation > 16 ? (dark ? .37f : .19f) :
            (dark ? .26f : std::min(.14f, elevation * .01f + .06f));
        layer(elevation, elevation * .5f, directional);
    }

    void UIElement::draw(Surface& surface, double alpha)
    {
        if (mux::runtime::markup::rendering_suspended(*this)) return;
        if (Visibility() != Xaml::Visibility::Visible)
        {
            if (compositionState && compositionState->visible && compositionState->hide && compositionVisual && surface.container)
            {
                if (auto previous = compositionVisual.Parent()) previous.Children().Remove(compositionVisual);
                surface.container.Children().InsertAtTop(compositionVisual);
                compositionState->present(self(), false);
            }
            else if (compositionState) compositionState->visible = false;
            return;
        }
        Rect r{ 0, 0, bounds.Width, bounds.Height };
        auto previous = surface.transform;
        auto previousClip = surface.clip;
        auto container = surface.container;
        auto x = surface.originX, y = surface.originY;
        if (container)
        {
            GetVisualInternal();
            try { sync_visual(true); }
            catch (winrt::hresult_error const& error)
            {
                if (error.code() != RO_E_CLOSED) throw;
                // A cached visual may have closed before the element was drawn in an overlay.
                compositionVisual = nullptr;
                presented.reset();
                GetVisualInternal();
                sync_visual(true);
            }
            apply_lights();
            compositionVisual.Children().RemoveAll();
            if (auto old = compositionVisual.Parent()) old.Children().Remove(compositionVisual);
            if (!compositionState || !compositionState->redirected()) container.Children().InsertAtTop(compositionVisual);
            surface.container = compositionVisual;
            surface.originX = r.X;
            surface.originY = r.Y;
        }
        else
        {
            alpha *= Opacity();
            surface.transform = world_transform();
            if (auto clip = local_clip())
            {
                auto m = surface.transform;
                auto a = m.TransformPoint({ clip->X, clip->Y });
                auto b = m.TransformPoint({ clip->X + clip->Width, clip->Y + clip->Height });
                auto c = m.TransformPoint({ clip->X + clip->Width, clip->Y });
                auto d = m.TransformPoint({ clip->X, clip->Y + clip->Height });
                auto left = std::min({ a.x, b.x, c.x, d.x }), top = std::min({ a.y, b.y, c.y, d.y });
                auto right = std::max({ a.x, b.x, c.x, d.x }), bottom = std::max({ a.y, b.y, c.y, d.y });
                if (previousClip)
                {
                    left = std::max(left, previousClip->X);
                    top = std::max(top, previousClip->Y);
                    right = std::min(right, previousClip->X + previousClip->Width);
                    bottom = std::min(bottom, previousClip->Y + previousClip->Height);
                }
                surface.clip = Rect{ left, top, std::max(0.f, right - left), std::max(0.f, bottom - top) };
            }
        }
        draw_shadow(*this, surface, alpha);
        {
            Media::implementation::ImageBrush::PaintScope scope(*this);
            paint(surface, r, alpha);
        }
        for (auto& child : stacking_order()) node(child).draw(surface, alpha);
        if (compositionState && surface.container)
        {
            if (!compositionState->overlays.empty()) compositionState->draw_transitions(surface, alpha);
            if (auto child = compositionState->child)
            {
                if (auto owner = child.Parent()) owner.Children().Remove(child);
                surface.container.Children().InsertAtTop(child);
            }
            compositionState->present(self(), true);
        }
        surface.transform = previous;
        surface.clip = previousClip;
        surface.container = container;
        surface.originX = x;
        surface.originY = y;
    }

    UIElement::Visual UIElement::hit(float x, float y)
    {
        if (Visibility() != Xaml::Visibility::Visible || !IsHitTestVisible() || !enabled()) return nullptr;
        auto inverse = world_transform();
        if (!inverse.Invert()) return nullptr;
        auto point = inverse.TransformPoint({ x, y });
        if (auto clip = local_clip())
            if (point.x < clip->X || point.y < clip->Y || point.x >= clip->X + clip->Width ||
                point.y >= clip->Y + clip->Height) return nullptr;
        if (auto glyphs = self().try_as<Documents::Glyphs>())
            return winrt::get_self<Documents::implementation::Glyphs>(glyphs)->contains(point.x, point.y) ? self() : nullptr;
        if (point.x < 0 || point.y < 0 || point.x >= bounds.Width || point.y >= bounds.Height) return nullptr;
        auto list = stacking_order();
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            if (auto found = node(*it).hit(x, y)) return found;
        if (auto shape = self().try_as<Shapes::Shape>())
            if (!winrt::get_self<Shapes::implementation::Shape>(shape)->contains(point.x, point.y)) return nullptr;
        return self();
    }
}
