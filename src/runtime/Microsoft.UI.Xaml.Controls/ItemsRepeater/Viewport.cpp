// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/VirtualizingLayoutContext/VirtualizingLayoutContext.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void ItemsRepeater::replacing(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replacing(key, old, next);
        if ((measuring || arranging) &&
            (&key == &ItemsSourceDescriptor || &key == &ItemTemplateDescriptor || &key == &LayoutDescriptor))
            throw hresult_error(E_FAIL, L"Cannot change the source, template or layout during layout.");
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
        anchorRendering.revoke();
        bringTarget = nullptr;
        cache = {};
    }

    void ItemsRepeater::changing_root(bool live)
    {
        if (!live)
        {
            disconnect_scrollers();
            madeAnchor = nullptr;
            outside = false;
        }
        FrameworkElement::changing_root(live);
    }

    void ItemsRepeater::register_candidates()
    {
        auto provider = anchor_provider();
        if (!provider) return;
        auto target = bringTarget.get();
        for (auto const& item : entries)
        {
            auto element = item->element.get();
            bool candidate = !target || element == target;
            if (candidate == item->registered) continue;
            if (candidate) provider.RegisterAnchorCandidate(element);
            else provider.UnregisterAnchorCandidate(element);
            item->registered = candidate;
        }
    }

    void ItemsRepeater::release_anchor_on_render()
    {
        if (anchorRendering) return;
        anchorRendering = Media::CompositionTarget::Rendering(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get())
            {
                owner->anchorRendering.revoke();
                owner->bringTarget = nullptr;
                owner->madeAnchor = nullptr;
                // Once the final scroll offset is known, measure again with the
                // actual viewport instead of positioning the anchor at its origin.
                if (std::exchange(owner->outside, false)) owner->InvalidateMeasure();
                owner->register_candidates();
            }
        });
    }

    void ItemsRepeater::OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const& args)
    {
        if (args.Handled() || scrollers.empty()) return;
        auto target = args.TargetElement();
        if (target == self()) return;
        while (target && node(target).visual_parent() != self()) target = node(target).visual_parent();
        if (!target || GetElementIndex(target) < 0) return;

        // Animating across disconnected ranges would expose unrealized items.
        if (outside && target == madeAnchor.get()) args.AnimationDesired(false);
        bringTarget = target;
        release_anchor_on_render();
        register_candidates();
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
        auto previous = state->realization;
        Rect next{ window.X - cache.Width, window.Y - cache.Height,
            window.Width + 2 * cache.Width, window.Height + 2 * cache.Height };
        // A distant jump starts with the visible items and grows its own cache.
        if (previous.Width <= 0 || previous.Height <= 0 || next.Width <= 0 || next.Height <= 0 ||
            previous.X + previous.Width <= next.X || previous.Y + previous.Height <= next.Y ||
            next.X + next.Width <= previous.X || next.Y + next.Height <= previous.Y)
        {
            cache = {};
            next = window;
        }
        state->realization = next;
    }

    void ItemsRepeater::after_arrange(Size extent)
    {
        auto typed = context.get().try_as<Controls::VirtualizingLayoutContext>();
        if (!typed || scrollers.empty())
        {
            madeAnchor = nullptr;
            outside = false;
            return;
        }
        if (madeAnchor.get()) release_anchor_on_render();
        register_candidates();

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
