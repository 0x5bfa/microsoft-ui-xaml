// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Window/Window.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    double Window::scale() const
    {
        return double(GetDpiForWindow(handle)) / USER_DEFAULT_SCREEN_DPI;
    }

    bool Window::overlapped() const
    {
        return appWindow && !!appWindow.Presenter().try_as<Presenter>();
    }

    SIZE Window::frame_pixels()
    {
        if (!IsZoomed(handle) && !IsIconic(handle))
        {
            RECT window{}, client{};
            check_bool(GetWindowRect(handle, &window));
            check_bool(GetClientRect(handle, &client));
            return { window.right - window.left - client.right, window.bottom - window.top - client.bottom };
        }

        auto factor = scale();
        return { LONG(std::round(frameDips.Width * factor)), LONG(std::round(frameDips.Height * factor)) };
    }

    void Window::remember_size()
    {
        if (closed || !overlapped()) return;
        if (!IsZoomed(handle) && !IsIconic(handle))
        {
            auto pixels = frame_pixels();
            auto factor = scale();
            frameDips = { float(pixels.cx / factor), float(pixels.cy / factor) };
        }
        restored = restored_size();
    }

    Window::Size Window::restored_size()
    {
        if (closed || !overlapped()) return restored;
        if (!IsIconic(handle) && !IsZoomed(handle))
        {
            auto bounds = Bounds();
            return { bounds.Width, bounds.Height };
        }
        WINDOWPLACEMENT info{ sizeof(info) };
        if (!GetWindowPlacement(handle, &info) || IsRectEmpty(&info.rcNormalPosition)) return restored;
        auto frame = frame_pixels();
        auto factor = scale();
        auto r = info.rcNormalPosition;
        return { float((r.right - r.left - frame.cx) / factor), float((r.bottom - r.top - frame.cy) / factor) };
    }

    double Window::Width()
    {
        tracking.check_thread();
        return pendingWidth ? *pendingWidth : restored_size().Width;
    }

    double Window::Height()
    {
        tracking.check_thread();
        return pendingHeight ? *pendingHeight : restored_size().Height;
    }

    void Window::Width(double value)
    {
        tracking.check_thread();
        if (value < 0 || !std::isfinite(value)) throw hresult_invalid_argument();
        pendingWidth = value;
        if (shown || activating) apply_size();
    }

    void Window::Height(double value)
    {
        tracking.check_thread();
        if (value < 0 || !std::isfinite(value)) throw hresult_invalid_argument();
        pendingHeight = value;
        explicitHeight = true;
        if (shown || activating) apply_size();
    }

    void Window::apply_size()
    {
        if (closed || applyingPlacement || (!pendingWidth && !pendingHeight) || !overlapped()) return;
        auto frame = frame_pixels();
        auto pixels = [factor = scale()](double value, LONG chrome)
        {
            // WM_SIZE carries each dimension in one WORD.
            return LONG(std::clamp(std::round(value * factor) + chrome, 0., 65535.));
        };
        auto width = std::exchange(pendingWidth, std::nullopt);
        auto height = std::exchange(pendingHeight, std::nullopt);
        WINDOWPLACEMENT info{ sizeof(info) };
        check_bool(GetWindowPlacement(handle, &info));
        bool iconic = IsZoomed(handle) || IsIconic(handle);
        auto& r = info.rcNormalPosition;
        if (!iconic || IsRectEmpty(&r)) check_bool(GetWindowRect(handle, &r));
        if (width) r.right = r.left + pixels(*width, frame.cx);
        if (height) r.bottom = r.top + pixels(*height, frame.cy);

        auto previous = std::exchange(sizing, true);
        struct Reset { bool& flag; bool old; ~Reset() { flag = old; } } reset{ sizing, previous };
        if (iconic) check_bool(SetWindowPlacement(handle, &info));
        else check_bool(SetWindowPos(handle, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
            SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_NOZORDER));
        remember_size();
    }

    double Window::limit(Dimension which)
    {
        tracking.check_thread();
        return limits[which].value_or(which < MaxX ? 0. : std::numeric_limits<double>::infinity());
    }

    void Window::limit(Dimension which, double value)
    {
        tracking.check_thread();
        if (!(value >= 0) || (which < MaxX && !std::isfinite(value))) throw hresult_invalid_argument();
        if (limit(which) == value) return;
        limits[which] = value;
        apply_limits(which);
    }

    void Window::apply_limits(Dimension which, bool clear)
    {
        if (closed || !appWindow) return;
        auto presenter = appWindow.Presenter().try_as<UI::Windowing::IOverlappedPresenter3>();
        if (!presenter) return;
        auto frame = frame_pixels();
        auto factor = scale();
        for (auto key : { MinX, MinY, MaxX, MaxY })
        {
            if (closed) break;
            auto& limit = limits[key];
            if (!limit || (which != All && key != which)) continue;
            auto requested = *limit;
            winrt::Windows::Foundation::IReference<int32_t> pixels{ nullptr };
            if (!clear && (key < MaxX ? requested > 0 : std::isfinite(requested)))
            {
                auto chrome = key == MinX || key == MaxX ? frame.cx : frame.cy;
                auto outer = std::clamp(std::round(requested * factor) + chrome, 0., double(INT_MAX));
                pixels = box_value(int32_t(outer)).as<winrt::Windows::Foundation::IReference<int32_t>>();
            }
            switch (key)
            {
            case MinX: presenter.PreferredMinimumWidth(pixels); break;
            case MinY: presenter.PreferredMinimumHeight(pixels); break;
            case MaxX: presenter.PreferredMaximumWidth(pixels); break;
            case MaxY: presenter.PreferredMaximumHeight(pixels); break;
            default: break;
            }
            // A setter can reenter through WM_SIZE. Preserve any newer request.
            if (!clear && !pixels && limit == requested) limit.reset();
        }
    }
}
