// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/VirtualSurfaceImageSource/VirtualSurfaceImageSource.mux.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    namespace
    {
        // Subtracting a rectangle leaves at most four disjoint strips.
        // Keep the result in source pixels, including partial edge tiles.
        void subtract(std::vector<RECT>& region, RECT const& rect)
        {
            std::vector<RECT> next;
            for (auto const& r : region)
            {
                RECT cut{};
                if (!IntersectRect(&cut, &r, &rect))
                {
                    next.push_back(r);
                    continue;
                }
                if (r.top < cut.top) next.push_back({ r.left, r.top, r.right, cut.top });
                if (r.bottom > cut.bottom) next.push_back({ r.left, cut.bottom, r.right, r.bottom });
                if (r.left < cut.left) next.push_back({ r.left, cut.top, cut.left, cut.bottom });
                if (r.right > cut.right) next.push_back({ cut.right, cut.top, r.right, cut.bottom });
            }
            region.swap(next);
        }
    }

    VirtualSurfaceImageSource::VirtualSurfaceImageSource(int32_t width, int32_t height, bool opaque)
    {
        initialize(width, height, opaque);
        if (width && height) invalid.push_back(bounds());
    }

    int32_t VirtualSurfaceImageSource::query_interface_tearoff(guid const& id, void** result) const noexcept
    {
        if (id != guid{ __uuidof(surfaces::Native) } && id != guid{ __uuidof(surfaces::Virtual) })
            return SurfaceImageSource::query_interface_tearoff(id, result);
        if (!on_ui_thread()) return RPC_E_WRONG_THREAD;
        *result = static_cast<surfaces::Virtual*>(&interop);
        interop.AddRef();
        return S_OK;
    }

    RECT VirtualSurfaceImageSource::bounds() const
    {
        return { 0, 0, LONG(current.width), LONG(current.height) };
    }

    void VirtualSurfaceImageSource::visible_region(winrt::Windows::Foundation::Rect const& area)
    {
        auto coordinate = [](float value, uint32_t limit)
        {
            return LONG(std::clamp(double(value), 0., double(limit)));
        };
        RECT next{ coordinate(std::floor(area.X), current.width), coordinate(std::floor(area.Y), current.height),
            coordinate(std::ceil(area.X + area.Width), current.width), coordinate(std::ceil(area.Y + area.Height), current.height) };
        if (IsRectEmpty(&next) || area.Width <= 0 || area.Height <= 0) next = {};
        if (!collected) pendingVisible = next;
        else UnionRect(&pendingVisible, &pendingVisible, &next);
        collected = true;
        schedule();
    }

    void VirtualSurfaceImageSource::schedule()
    {
        if (queued) return;
        auto queue = DispatcherQueue();
        if (!queue) return;
        queued = queue.TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, [weak = public_weak<VirtualSurfaceImageSource>()]
        {
            if (auto image = weak.get()) image->dispatch();
        });
    }

    void VirtualSurfaceImageSource::dispatch()
    {
        queued = false;
        if (collected)
        {
            visible = pendingVisible;
            collected = false;
        }
        needed.clear();
        if (IsRectEmpty(&visible) || invalid.empty() || drawing()) return;
        // Align the viewport to the 504-pixel atlas tiles and prefetch one
        // neighboring tile on each side for scrolling.
        constexpr int64_t tile = 504;
        auto leading = [](LONG p) { return LONG(std::max<int64_t>(0, (p / tile - 1) * tile)); };
        auto trailing = [](LONG p, uint32_t limit)
        {
            return LONG(std::min<int64_t>(limit, ((p + tile - 1) / tile + 1) * tile));
        };
        RECT desired{ leading(visible.left), leading(visible.top),
            trailing(visible.right, current.width), trailing(visible.bottom, current.height) };
        for (auto const& rect : invalid)
        {
            RECT intersection{};
            if (IntersectRect(&intersection, &desired, &rect)) needed.push_back(intersection);
        }
        auto sink = callback;
        if (sink && !needed.empty()) (void)sink->UpdatesNeeded();
    }

    void VirtualSurfaceImageSource::dirty(RECT const& rect)
    {
        if (IsRectEmpty(&rect)) return;
        subtract(invalid, rect);
        invalid.push_back(rect);
        schedule();
    }

    void VirtualSurfaceImageSource::updated(RECT const& rect)
    {
        subtract(invalid, rect);
    }

    void VirtualSurfaceImageSource::contents_lost()
    {
        SurfaceImageSource::contents_lost();
        dirty(bounds());
    }

    HRESULT __stdcall VirtualSurfaceImageSource::Interop::Invalidate(RECT rect) noexcept try
    {
        if (!image.on_ui_thread()) return RPC_E_WRONG_THREAD;
        if (image.drawing()) return E_FAIL;
        auto full = image.bounds();
        if (rect.left < 0 || rect.top < 0 || rect.left > rect.right || rect.top > rect.bottom ||
            rect.right > full.right || rect.bottom > full.bottom) return E_INVALIDARG;
        image.dirty(rect);
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT __stdcall VirtualSurfaceImageSource::Interop::GetUpdateRectCount(DWORD* count) noexcept
    {
        if (!image.on_ui_thread()) return RPC_E_WRONG_THREAD;
        if (!count) return E_POINTER;
        *count = DWORD(image.needed.size());
        return S_OK;
    }

    HRESULT __stdcall VirtualSurfaceImageSource::Interop::GetUpdateRects(RECT* rects, DWORD count) noexcept
    {
        if (!image.on_ui_thread()) return RPC_E_WRONG_THREAD;
        if (count && !rects) return E_POINTER;
        for (DWORD i = 0; i < count; ++i) rects[i] = i < image.needed.size() ? image.needed[i] : RECT{};
        return S_OK;
    }

    HRESULT __stdcall VirtualSurfaceImageSource::Interop::GetVisibleBounds(RECT* result) noexcept
    {
        if (!image.on_ui_thread()) return RPC_E_WRONG_THREAD;
        if (!result) return E_POINTER;
        *result = image.visible;
        return S_OK;
    }

    HRESULT __stdcall VirtualSurfaceImageSource::Interop::RegisterForUpdatesNeeded(surfaces::Updates* value) noexcept try
    {
        if (!image.on_ui_thread()) return RPC_E_WRONG_THREAD;
        if (value == image.callback.get()) return S_OK;
        com_ptr<surfaces::Updates> next;
        if (value) next.copy_from(value);
        std::swap(next, image.callback);
        if (value) image.schedule();
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    HRESULT __stdcall VirtualSurfaceImageSource::Interop::Resize(INT width, INT height) noexcept try
    {
        if (!image.on_ui_thread()) return RPC_E_WRONG_THREAD;
        auto old = image.bounds();
        image.resize(width, height);
        auto bounds = image.bounds();
        auto& invalid = image.invalid;
        for (auto& rect : invalid) IntersectRect(&rect, &rect, &bounds);
        std::erase_if(invalid, [](RECT const& rect) { return IsRectEmpty(&rect); });
        if (width > old.right) image.dirty({ old.right, 0, width, height });
        if (height > old.bottom) image.dirty({ 0, old.bottom, std::min<LONG>(width, old.right), height });
        IntersectRect(&image.visible, &image.visible, &bounds);
        IntersectRect(&image.pendingVisible, &image.pendingVisible, &bounds);
        image.schedule();
        image.invalidate();
        return S_OK;
    }
    catch (...) { return to_hresult(); }
}
