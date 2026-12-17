// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/VirtualSurfaceImageSource/VirtualSurfaceImageSource.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

namespace winrt::Microsoft::UI::Xaml::Media::Imaging::implementation
{
    namespace
    {
        constexpr int64_t tile = 504;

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
        auto previous = visible;
        if (collected)
        {
            visible = pendingVisible;
            collected = false;
        }
        needed.clear();
        if (IsRectEmpty(&visible))
        {
            priority = {};
            release_standby({});
            return;
        }
        // Request the visible atlas tiles and the leading edge of a scroll
        // first. The next turn fills the rest of the one-tile guard band.
        auto leading = [](LONG p, bool expand)
        {
            return LONG(std::max<int64_t>(0, (p / tile - int(expand)) * tile));
        };
        auto trailing = [](LONG p, uint32_t limit, bool expand)
        {
            return LONG(std::min<int64_t>(limit, ((p + tile - 1) / tile + int(expand)) * tile));
        };
        RECT desired{ leading(visible.left, true), leading(visible.top, true),
            trailing(visible.right, current.width, true), trailing(visible.bottom, current.height, true) };
        bool first = false;
        if (!EqualRect(&previous, &visible) || IsRectEmpty(&priority))
        {
            bool scroll = visible.right - visible.left == previous.right - previous.left &&
                visible.bottom - visible.top == previous.bottom - previous.top;
            RECT next{ leading(visible.left, scroll && visible.left < previous.left),
                leading(visible.top, scroll && visible.top < previous.top),
                trailing(visible.right, current.width, scroll && visible.right > previous.right),
                trailing(visible.bottom, current.height, scroll && visible.bottom > previous.bottom) };
            first = !EqualRect(&priority, &next);
            priority = next;
        }
        release_standby(desired);
        if (invalid.empty() || drawing()) return;
        auto limit = max_texture_size();
        auto collect = [&](RECT const& area)
        {
            for (auto const& rect : invalid)
            {
                RECT cut{};
                if (!IntersectRect(&cut, &area, &rect)) continue;
                for (int64_t y = cut.top; y < cut.bottom; y += limit)
                    for (int64_t x = cut.left; x < cut.right; x += limit)
                        needed.push_back({ LONG(x), LONG(y), LONG(std::min<int64_t>(cut.right, x + limit)),
                            LONG(std::min<int64_t>(cut.bottom, y + limit)) });
            }
        };
        if (first) collect(priority);
        if (needed.empty()) collect(desired);
        else schedule();
        auto sink = callback;
        if (sink && !needed.empty()) (void)sink->UpdatesNeeded();
    }

    void VirtualSurfaceImageSource::release_standby(RECT const& desired)
    {
        constexpr ULONGLONG maxAge = 2048;
        constexpr size_t maxTiles = 150;
        auto now = GetTickCount64();
        std::vector<Tiles::iterator> standby;
        for (auto it = tiles.begin(); it != tiles.end(); ++it)
        {
            auto [x, y] = it->first;
            auto& slot = it->second;
            RECT area{ x, y, x + LONG(slot.frame.width), y + LONG(slot.frame.height) }, overlap{};
            if (IntersectRect(&overlap, &area, &desired)) slot.used = now;
            else standby.push_back(it);
        }
        std::sort(standby.begin(), standby.end(), [](auto a, auto b) { return a->second.used < b->second.used; });
        if (expiry) expiry.Stop();
        for (auto it : standby)
        {
            auto age = now - it->second.used;
            if (tiles.size() <= maxTiles && age < maxAge)
            {
                if (!expiry)
                {
                    expiry = DispatcherQueue().CreateTimer();
                    expiry.IsRepeating(false);
                    expiry.Tick([weak = public_weak<VirtualSurfaceImageSource>()](auto const&, auto const&)
                    {
                        if (auto image = weak.get()) image->schedule();
                    });
                }
                expiry.Interval(std::chrono::milliseconds{ int64_t(maxAge - age) });
                expiry.Start();
                break;
            }
            auto [x, y] = it->first;
            auto const& frame = it->second.frame;
            RECT released{ x, y, x + LONG(frame.width), y + LONG(frame.height) };
            subtract(invalid, released);
            invalid.push_back(released);
            tiles.erase(it);
        }
    }

    void VirtualSurfaceImageSource::dirty(RECT const& rect)
    {
        if (IsRectEmpty(&rect)) return;
        subtract(invalid, rect);
        invalid.push_back(rect);
        schedule();
    }

    mux::runtime::Rect VirtualSurfaceImageSource::viewport(Xaml::implementation::UIElement* owner, mux::runtime::Rect const& bounds)
    {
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

    std::vector<VirtualSurfaceImageSource::Tile> VirtualSurfaceImageSource::snapshot(mux::runtime::Rect const& area) const
    {
        std::vector<Tile> result;
        for (auto const& [origin, slot] : tiles)
        {
            auto [x, y] = origin;
            auto const& frame = slot.frame;
            if (x < area.X + area.Width && y < area.Y + area.Height &&
                x + frame.width > area.X && y + frame.height > area.Y)
                result.push_back({ x, y, frame });
        }
        return result;
    }

    void VirtualSurfaceImageSource::store(RECT const& rect, Frame const& pixels)
    {
        // Use 64-bit tile boundaries so a final partial tile at INT_MAX
        // cannot wrap. Published snapshots may still be queued for rendering.
        Tiles next = tiles;
        for (auto y = rect.top / tile * tile; y < rect.bottom; y += tile)
            for (auto x = rect.left / tile * tile; x < rect.right; x += tile)
            {
                RECT area{ LONG(x), LONG(y), LONG(std::min<int64_t>(x + tile, current.width)),
                    LONG(std::min<int64_t>(y + tile, current.height)) };
                auto& slot = next[{ area.left, area.top }];
                slot.frame = compose(area, slot.frame, rect, pixels);
                slot.used = GetTickCount64();
            }
        subtract(invalid, rect);
        tiles.swap(next);
    }

    void VirtualSurfaceImageSource::trim(RECT const& bounds)
    {
        for (auto it = tiles.begin(); it != tiles.end(); )
        {
            auto [x, y] = it->first;
            auto& frame = it->second.frame;
            if (x >= bounds.right || y >= bounds.bottom)
            {
                it = tiles.erase(it);
                continue;
            }
            if (x + LONG(frame.width) > bounds.right || y + LONG(frame.height) > bounds.bottom)
            {
                RECT area{ x, y, std::min(bounds.right, x + LONG(frame.width)), std::min(bounds.bottom, y + LONG(frame.height)) };
                frame = compose(area, frame, {}, {});
            }
            ++it;
        }
    }

    void VirtualSurfaceImageSource::contents_lost()
    {
        tiles.clear();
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
        image.trim(bounds);
        image.priority = {};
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

    bool VirtualSurfaceImageSource::ready() const { return !tiles.empty(); }
}
