// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.types.g.h"

namespace mux::runtime
{
    using namespace winrt;
    using Root = xaml::implementation::XamlRoot;
    using Node = xaml::implementation::UIElement;

    void Surface::fill(Rect const& r, xaml::Media::Brush const& brush, double alpha)
    {
        auto solid = brush.try_as<xaml::Media::SolidColorBrush>();
        if (!solid || r.Width <= 0 || r.Height <= 0) return;
        auto c = solid.Color();
        auto a = std::clamp(int(std::round(c.A * brush.Opacity() * alpha)), 0, 255);
        if (container)
        {
            auto compositor = container.Compositor();
            auto sprite = compositor.CreateSpriteVisual();
            sprite.Offset({ r.X - originX, r.Y - originY, 0 });
            sprite.Size({ r.Width, r.Height });
            c.A = uint8_t(a);
            sprite.Brush(compositor.CreateColorBrush(c));
            container.Children().InsertAtTop(sprite);
            return;
        }
        int left = std::max(0, int(std::round((r.X - originX) * scale)));
        int top = std::max(0, int(std::round((r.Y - originY) * scaleY)));
        int right = std::min(width, int(std::round((r.X - originX + r.Width) * scale)));
        int bottom = std::min(height, int(std::round((r.Y - originY + r.Height) * scaleY)));
        for (int y = top; y < bottom; ++y)
            for (int x = left; x < right; ++x)
            {
                auto& pixel = pixels[size_t(y) * width + x];
                auto blend = [pixel, a](int channel, int shift)
                {
                    return ((channel * a + ((pixel >> shift) & 255) * (255 - a) + 127) / 255) << shift;
                };
                pixel = blend(c.R, 16) | blend(c.G, 8) | blend(c.B, 0) | blend(255, 24);
            }
    }

    void Surface::box(Rect const& r, xaml::Media::Brush const& bg, xaml::Media::Brush const& border,
        xaml::Thickness const& t, double alpha)
    {
        fill(r, bg, alpha);
        if (!border) return;
        float l = float(t.Left), b = float(t.Bottom), u = float(t.Top), w = float(t.Right);
        fill({ r.X, r.Y, r.Width, u }, border, alpha);
        fill({ r.X, r.Y + r.Height - b, r.Width, b }, border, alpha);
        fill({ r.X, r.Y + u, l, r.Height - u - b }, border, alpha);
        fill({ r.X + r.Width - w, r.Y + u, w, r.Height - u - b }, border, alpha);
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
        detach_automation(automation);
        content(nullptr);
        if (composition) composition.Children().RemoveAll();
        composition = nullptr;
        get_self<Root>(root)->island = nullptr;
        mouse = nullptr;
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
        if (next && (next.XamlRoot() || Node::node(next).parent.get())) throw hresult_invalid_argument();
        state->content = nullptr;
        if (old) Node::node(old).connect(nullptr);
        if (!root || state->content || (closing && next)) return;
        state->content = next;
        if (next) Node::node(next).connect(root);
        invalidate();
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
            else frame.pixels.assign(size_t(frame.width) * frame.height, 0);
            if (auto visual = root.Content())
            {
                visual.Measure(size);
                if (!root || root.Content() != visual) continue;
                visual.Arrange({ 0, 0, size.Width, size.Height });
                if (root && root.Content() == visual) Node::node(visual).draw(frame, 1);
            }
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
        case WM_KEYDOWN: case WM_KEYUP: key(Key(w), msg == WM_KEYDOWN); break;
        case WM_LBUTTONDOWN: pointer(PointerAction::Down, x, y); if (window && captured.get()) SetCapture(window); break;
        case WM_LBUTTONUP: pointer(PointerAction::Up, x, y); if (window && GetCapture() == window) ReleaseCapture(); break;
        case WM_MOUSEMOVE: pointer(PointerAction::Move, x, y); break;
        case WM_CAPTURECHANGED: if (captured.get()) pointer(PointerAction::Lost, x, y); break;
        case WM_KILLFOCUS: focus(nullptr, xaml::FocusState::Unfocused); break;
        case WM_DESTROY: close(); break;
        default: return false;
        }
        return true;
    }
}

namespace winrt::Microsoft::UI::Xaml::implementation
{
    void UIElement::draw(Surface& surface, double alpha)
    {
        if (Visibility() != Xaml::Visibility::Visible) return;
        auto r = absolute();
        auto container = surface.container;
        auto x = surface.originX, y = surface.originY;
        if (container)
        {
            GetVisualInternal();
            sync_visual();
            compositionVisual.Children().RemoveAll();
            if (auto old = compositionVisual.Parent()) old.Children().Remove(compositionVisual);
            container.Children().InsertAtTop(compositionVisual);
            surface.container = compositionVisual;
            surface.originX = r.X;
            surface.originY = r.Y;
        }
        else alpha *= Opacity();
        paint(surface, r, alpha);
        for (auto& child : children()) node(child).draw(surface, alpha);
        surface.container = container;
        surface.originX = x;
        surface.originY = y;
    }

    UIElement::Visual UIElement::hit(float x, float y)
    {
        auto r = absolute();
        if (Visibility() != Xaml::Visibility::Visible || !IsHitTestVisible() || !enabled() ||
            x < r.X || y < r.Y || x >= r.X + r.Width || y >= r.Y + r.Height) return nullptr;
        auto list = children();
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            if (auto found = node(*it).hit(x, y)) return found;
        return self();
    }
}
