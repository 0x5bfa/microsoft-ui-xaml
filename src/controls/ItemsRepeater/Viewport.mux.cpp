// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ItemsRepeater/ItemsRepeater.mux.h"
#include "controls/ScrollViewer/ScrollViewer.mux.h"
#include "controls/VirtualizingLayoutContext/VirtualizingLayoutContext.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void ItemsRepeater::replacing(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replacing(key, old, next);
        if (&key == &HorizontalCacheLengthDescriptor || &key == &VerticalCacheLengthDescriptor)
        {
            auto length = unbox_value<double>(next);
            if (!std::isfinite(length) || length < 0) throw hresult_invalid_argument();
        }
    }

    Controls::IScrollAnchorProvider ItemsRepeater::anchor_provider()
    {
        return scrollers.empty() ? nullptr : scrollers.front().owner.get().try_as<Controls::IScrollAnchorProvider>();
    }

    void ItemsRepeater::disconnect_scrollers()
    {
        auto provider = anchor_provider();
        for (auto const& item : entries)
            if (std::exchange(item->registered, false) && provider)
                provider.UnregisterAnchorCandidate(item->element.get());
        scrollers.clear();
        cache = {};
    }

    void ItemsRepeater::changing_root(bool live)
    {
        if (!live) disconnect_scrollers();
        FrameworkElement::changing_root(live);
    }

    void ItemsRepeater::update_viewport(Controls::VirtualizingLayoutContext const& typed)
    {
        auto state = get_self<VirtualizingLayoutContext>(typed);
        Visuals parents;
        for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
        {
            // ScrollView delegates scrolling and anchor registration to its template part.
            // Observe that part once, including when a ScrollPresenter is used on its own.
            if (parent.try_as<Controls::ScrollViewer>() || parent.try_as<Primitives::ScrollPresenter>())
                parents.push_back(parent);
        }

        if (!std::equal(scrollers.begin(), scrollers.end(), parents.begin(), parents.end(),
            [](auto const& item, auto const& parent) { return item.owner.get() == parent; }))
        {
            disconnect_scrollers();
            auto invalidate = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->InvalidateMeasure();
            };
            for (auto const& parent : parents)
            {
                auto& item = scrollers.emplace_back();
                item.owner = parent;
                item.size = parent.as<Element>().SizeChanged(auto_revoke, invalidate);
                if (auto viewer = parent.try_as<Controls::ScrollViewer>())
                    item.viewer = viewer.ViewChanged(auto_revoke, invalidate);
                else
                    item.presenter = parent.as<Primitives::ScrollPresenter>().ViewChanged(auto_revoke, invalidate);
            }
        }

        Rect window{ 0, 0, INFINITY, INFINITY };
        bool first = true;
        for (auto const& parent : parents)
        {
            Rect view{};
            Visual content{ nullptr };
            if (auto viewer = parent.try_as<Controls::ScrollViewer>())
            {
                content = viewer.Content().try_as<Visual>();
                view = get_self<ScrollViewer>(viewer)->viewport;
            }
            else
            {
                auto part = parent.as<Primitives::ScrollPresenter>();
                content = part.Content();
                auto zoom = part.ZoomFactor();
                auto available = node(parent).availableSize;
                view = { float(part.HorizontalOffset()) / zoom, float(part.VerticalOffset()) / zoom,
                    (part.ViewportWidth() > 0 ? float(part.ViewportWidth()) : available.Width) / zoom,
                    (part.ViewportHeight() > 0 ? float(part.ViewportHeight()) : available.Height) / zoom };
            }
            // Offsets are in zoomed coordinates. Project from the content root so a
            // stale arrange offset does not get subtracted again during a view change.
            if (content && content != self() && std::isfinite(view.Width) && std::isfinite(view.Height))
                view = content.TransformToVisual(self()).TransformBounds(view);
            if (first)
            {
                window = view;
                first = false;
            }
            else
            {
                auto right = std::min(window.X + window.Width, view.X + view.Width);
                auto bottom = std::min(window.Y + window.Height, view.Y + view.Height);
                window.X = std::max(window.X, view.X);
                window.Y = std::max(window.Y, view.Y);
                window.Width = std::max(0.f, right - window.X);
                window.Height = std::max(0.f, bottom - window.Y);
            }
        }

        auto anchor = madeAnchor.get();
        if (anchor && outside) window.X = window.Y = 0;
        else if (!parents.empty())
        {
            window.X += state->origin.X;
            window.Y += state->origin.Y;
        }
        if (!anchor)
            if (auto provider = anchor_provider())
            {
                anchor = provider.CurrentAnchor();
                while (anchor && node(anchor).visual_parent() != self()) anchor = node(anchor).visual_parent();
            }
        state->anchor = anchor ? GetElementIndex(anchor) : -1;
        state->viewport = window;
        state->realization = { window.X - cache.Width, window.Y - cache.Height,
            window.Width + 2 * cache.Width, window.Height + 2 * cache.Height };
    }

    void ItemsRepeater::after_arrange(Size extent)
    {
        madeAnchor = nullptr;
        outside = false;
        auto typed = context.get().try_as<Controls::VirtualizingLayoutContext>();
        if (!typed || scrollers.empty()) return;
        if (auto provider = anchor_provider())
            for (auto const& item : entries)
                if (!item->registered)
                {
                    provider.RegisterAnchorCandidate(item->element.get());
                    item->registered = true;
                }

        auto state = get_self<VirtualizingLayoutContext>(typed);
        auto view = state->viewport;
        auto grow = [](float offset, float length, float available, double factor, float current)
        {
            if (!std::isfinite(length)) return 0.f;
            auto reach = std::max(offset, available - offset - length);
            auto target = std::max(0.f, std::min(float(factor * length / 2), reach));
            return std::min(current + 40.f, target);
        };
        Size next{
            grow(view.X - state->origin.X, view.Width, extent.Width, HorizontalCacheLength(), cache.Width),
            grow(view.Y - state->origin.Y, view.Height, extent.Height, VerticalCacheLength(), cache.Height)
        };
        if (next == cache || cachePending) return;
        cache = next;
        if (auto queue = DispatcherQueue())
            cachePending = queue.TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, [weak = get_weak()]
            {
                if (auto owner = weak.get())
                {
                    owner->cachePending = false;
                    owner->InvalidateMeasure();
                }
            });
    }
}
