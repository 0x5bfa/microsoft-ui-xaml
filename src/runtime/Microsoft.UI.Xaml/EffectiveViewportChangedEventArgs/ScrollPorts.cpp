// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/Manipulation.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/Transform/Transform.mux.h"
#include "runtime/Microsoft.UI.Xaml/EffectiveViewportChangedEventArgs/EffectiveViewportChangedEventArgs.mux.h"

namespace mux::runtime
{
    using namespace winrt;
    namespace
    {
        using Node = xaml::implementation::UIElement;
        using Args = xaml::EffectiveViewportChangedEventArgs;
        using Handler = winrt::Windows::Foundation::TypedEventHandler<xaml::FrameworkElement, Args>;
        constexpr std::wstring_view changed = L"Microsoft.UI.Xaml.FrameworkElement.EffectiveViewportChanged";

        struct Viewports
        {
            Rect visible{}, largest{};
            double dx{}, dy{};
            bool operator==(Viewports const&) const = default;
        };

        // Intersect the current ranges and project the smallest available
        // viewport onto the nearest edge of every larger, nested range.
        void axis(std::vector<Rect> const& ports, bool horizontal, Rect const& item,
            float& start, float& length, float& maximumStart, float& maximumLength, double& distance)
        {
            auto offset = [horizontal](Rect const& r) { return horizontal ? r.X : r.Y; };
            auto extent = [horizontal](Rect const& r) { return horizontal ? r.Width : r.Height; };
            start = maximumStart = offset(ports.front());
            length = maximumLength = extent(ports.front());
            for (auto const& port : ports)
            {
                auto nearEdge = offset(port), size = extent(port), farEdge = nearEdge + size;
                auto end = std::min(start + length, farEdge);
                start = std::max(start, nearEdge);
                length = std::max(0.f, end - start);
                if (size <= maximumLength)
                {
                    maximumStart = nearEdge;
                    maximumLength = size;
                }
                else maximumStart = std::clamp(maximumStart, nearEdge, std::max(nearEdge, farEdge - maximumLength));
            }

            // Only the portion that fits in an inner viewport needs to be
            // brought into each successive ancestor.
            auto pos = offset(item), size = extent(item);
            for (auto it = ports.rbegin(); it != ports.rend(); ++it)
            {
                auto nearEdge = offset(*it), farEdge = nearEdge + extent(*it);
                auto leading = nearEdge - pos, trailing = farEdge - (pos + size);
                size = std::min(size, extent(*it));
                if (leading <= 0 && trailing >= 0) continue;
                if (leading > 0 && trailing < 0) pos = nearEdge;
                else if (std::abs(leading) <= std::abs(trailing))
                {
                    distance += std::abs(leading);
                    pos = nearEdge;
                }
                else
                {
                    distance += std::abs(trailing);
                    pos = farEdge - size;
                }
            }
        }

        Viewports compute(Node& node, std::vector<Rect> const& ports)
        {
            Viewports result;
            auto item = node.absolute();
            auto& visible = result.visible;
            auto& largest = result.largest;
            axis(ports, true, item, visible.X, visible.Width, largest.X, largest.Width, result.dx);
            axis(ports, false, item, visible.Y, visible.Height, largest.Y, largest.Height, result.dy);
            auto inverse = node.world_transform();
            constexpr Rect empty{ INFINITY, INFINITY, -INFINITY, -INFINITY };
            if (inverse.Invert())
            {
                auto transform = xaml::Media::implementation::Transform::project(inverse);
                visible = visible.Width > 0 && visible.Height > 0 ? transform.TransformBounds(visible) : empty;
                largest = transform.TransformBounds(largest);
            }
            else visible = largest = empty;
            return result;
        }

        struct Watch
        {
            struct Entry
            {
                weak_ref<Visual> target;
                Viewports values;
            };
            std::map<void*, Entry> previous;
            void collect(Visual const& parent, std::vector<Rect>& ports, std::map<void*, Entry>& next, std::vector<Entry>& pending)
            {
                bool port = is_scroll_port(parent);
                if (port) ports.push_back(Node::node(parent).absolute());
                for (auto const& child : Node::node(parent).children())
                {
                    if (!child || child.Visibility() == xaml::Visibility::Collapsed) continue;
                    auto& node = Node::node(child);
                    if (node.has_handler(changed))
                    {
                        auto id = get_abi(child);
                        auto values = compute(node, ports);
                        auto old = previous.find(id);
                        Entry entry{ make_weak(child), values };
                        next.emplace(id, entry);
                        if (old == previous.end() || old->second.target.get() != child || old->second.values != values)
                            pending.push_back(entry);
                    }
                    collect(child, ports, next, pending);
                }
                if (port) ports.pop_back();
            }

            void layout(Visual const& port)
            {
                // Only the outermost registered port walks a subtree. It runs
                // after nested layout, when all child bounds are available.
                for (auto parent = Node::node(port).visual_parent(); parent; parent = Node::node(parent).visual_parent())
                    if (is_scroll_port(parent)) { previous.clear(); return; }
                std::vector<Rect> ports;
                auto root = port.XamlRoot();
                if (root)
                {
                    auto size = root.Size();
                    ports.push_back({ 0, 0, size.Width, size.Height });
                }
                std::map<void*, Entry> next;
                std::vector<Entry> pending;
                collect(port, ports, next, pending);
                previous = std::move(next);
                // Snapshot the walk before allowing an event to reparent nodes.
                for (auto const& entry : pending)
                {
                    auto child = entry.target.get();
                    if (!child || child.XamlRoot() != root) continue;
                    auto const& v = entry.values;
                    auto args = make<xaml::implementation::EffectiveViewportChangedEventArgs>(v.visible, v.largest, v.dx, v.dy);
                    Node::node(child).raise<Handler>(changed, child.as<xaml::FrameworkElement>(), args);
                }
            }
        };
    }

    void observe_scroll_port(Visual const& element)
    {
        using Event = winrt::Windows::Foundation::EventHandler<Object>;
        Node::node(element).AddEvent(L"Microsoft.UI.Xaml.FrameworkElement.LayoutUpdated",
            Event([watch = std::make_shared<Watch>()](Object const& sender, Object const&)
            {
                watch->layout(sender.as<Visual>());
            }));
    }
}
