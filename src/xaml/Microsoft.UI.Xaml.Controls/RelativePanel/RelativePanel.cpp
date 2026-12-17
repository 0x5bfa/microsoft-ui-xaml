// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/RelativePanel/RelativePanel.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        constexpr winrt::hresult invalidConstraint{ static_cast<int32_t>(0x800F1000u) };

        // Resolve both axes with the same precedence: a panel edge, a sibling
        // edge, a sibling center, then the opposite edge of an adjacent item.
        struct Axis
        {
            bool panelStart{}, panelEnd{}, panelCenter{};
            Axis *alignStart{}, *alignEnd{}, *center{}, *after{}, *before{};
            bool leaf{ true };
            float start{}, length{}, desired{};

            bool centered() const
            {
                return !panelStart && !panelEnd && !alignStart && !alignEnd &&
                    (center || (panelCenter && !after && !before));
            }

            void constrain(float available)
            {
                start = 0;
                float end = available;
                if (!panelStart)
                {
                    if (alignStart)
                    {
                        alignStart->leaf = false;
                        start = alignStart->start;
                    }
                    else if (!center && after)
                    {
                        after->leaf = false;
                        start = after->start + after->length;
                    }
                }
                if (!panelEnd)
                {
                    if (alignEnd)
                    {
                        alignEnd->leaf = false;
                        end = alignEnd->start + alignEnd->length;
                    }
                    else if (!center && before)
                    {
                        before->leaf = false;
                        end = before->start;
                    }
                }
                if (center && centered())
                {
                    center->leaf = false;
                    float mid = center->start + center->length / 2;
                    float radius = std::min(mid, available - mid);
                    start = mid - radius;
                    end = mid + radius;
                }
                if (std::isfinite(available)) length = end - start;
                else { start = 0; length = available; }
            }

            void arrange(float natural)
            {
                desired = natural;
                bool left = panelStart || alignStart || (after && !center);
                bool right = panelEnd || alignEnd || (before && !center);
                if (left && right) return;
                float size = std::min(length, desired);
                if (std::isfinite(length))
                {
                    if (right) start += length - size;
                    else if (centered()) start += (length - size) / 2;
                }
                length = size;
            }
        };

        // Accumulate dependencies from each leaf. Reversing the direction
        // exchanges the leading and trailing sides of the same constraint.
        struct Extent
        {
            float low{}, high{};
            bool lowFixed{}, highFixed{};

            void accumulate(Axis const& a, float origin, bool positive)
            {
                float edge = origin + (positive ? a.desired : -a.desired);
                auto& outer = positive ? high : low;
                auto& inner = positive ? low : high;
                auto& outerFixed = positive ? highFixed : lowFixed;
                auto& innerFixed = positive ? lowFixed : highFixed;
                outer = positive ? std::max(outer, edge) : std::min(outer, edge);

                auto aligned = positive ? a.alignStart : a.alignEnd;
                auto opposite = positive ? a.alignEnd : a.alignStart;
                auto previous = positive ? a.after : a.before;
                auto next = positive ? a.before : a.after;
                if (positive ? a.panelStart : a.panelEnd)
                {
                    if (!outerFixed) outer = edge;
                    outerFixed = true;
                }
                else if (aligned)
                {
                    if (aligned != opposite) accumulate(*aligned, edge, !positive);
                }
                else if (!a.center && previous) accumulate(*previous, edge, positive);

                if (positive ? a.panelEnd : a.panelStart)
                {
                    if (!innerFixed) inner = origin;
                    else inner = positive ? std::min(inner, origin) : std::max(inner, origin);
                    innerFixed = true;
                }
                else if (opposite) accumulate(*opposite, origin, positive);
                else if (!a.center && next) accumulate(*next, origin, !positive);

                if (a.centered())
                {
                    float mid = (edge + origin) / 2;
                    if (a.center)
                    {
                        float other = mid + (positive ? -a.center->desired : a.center->desired) / 2;
                        inner = positive ? std::min(inner, other) : std::max(inner, other);
                        accumulate(*a.center, other, positive);
                    }
                    else
                    {
                        high = std::max(high - mid, mid - low) * 2;
                        low = 0;
                    }
                }
            }

            static float measure(Axis const& a)
            {
                if (!a.leaf) return 0;
                Extent result;
                result.accumulate(a, 0, true);
                return result.high - result.low;
            }
        };

        struct Node
        {
            Axis x, y;
            std::vector<Node*> dependencies;
            enum class State { Initial, Pending, Resolved } state{};
            size_t index{};
        };
    }

    Xaml::Thickness RelativePanel::inset()
    {
        auto p = Padding(), b = BorderThickness();
        return { p.Left + b.Left, p.Top + b.Top, p.Right + b.Right, p.Bottom + b.Bottom };
    }

    RelativePanel::Size RelativePanel::MeasureOverride(Size const& available) { return layout(available, true); }
    RelativePanel::Size RelativePanel::ArrangeOverride(Size const& size) { return layout(size, false); }

    RelativePanel::Size RelativePanel::layout(Size available, bool measure, std::span<LayoutSlot> slots)
    {
        auto p = inset();
        float w = float(p.Left + p.Right), h = float(p.Top + p.Bottom);
        Size limit{ std::max(0.f, available.Width - w), std::max(0.f, available.Height - h) };
        auto items = children();
        std::vector<Node> graph(items.size());
        std::map<hstring, Node*> names;
        std::map<Visual, Node*> references;
        for (size_t i = 0; i < items.size(); ++i)
        {
            graph[i].index = i;
            references.emplace(items[i], &graph[i]);
            if (auto element = items[i].try_as<Element>(); element && !element.Name().empty())
                names.emplace(element.Name(), &graph[i]);
        }

        for (auto& entry : graph)
        {
            auto const& item = items[entry.index];
            bool expanded{};
            auto resolve = [&](Object const& value, Axis Node::*axis) -> Axis*
            {
                if (!value) return nullptr;
                Node* target{};
                if (auto other = value.try_as<Visual>())
                {
                    auto it = references.find(other);
                    if (it == references.end())
                        throw hresult_error(invalidConstraint, L"RelativePanel reference is not a sibling.");
                    target = it->second;
                }
                else
                {
                    auto name = unbox_value_or<hstring>(value, hstring{});
                    if (name.empty()) return nullptr;
                    auto it = names.find(name);
                    if (it == names.end())
                    {
                        // Looking up a deferred XBF child can change the collection.
                        auto child = FindName(name).try_as<Visual>();
                        if (child && node(child).visual_parent() == self() && !references.contains(child))
                        {
                            expanded = true;
                            return nullptr;
                        }
                        throw hresult_error(invalidConstraint, L"RelativePanel sibling not found: " + name);
                    }
                    target = it->second;
                }
                entry.dependencies.push_back(target);
                return &(target->*axis);
            };
            auto& x = entry.x;
            auto& y = entry.y;
            x.before = resolve(GetLeftOf(item), &Node::x);
            y.before = resolve(GetAbove(item), &Node::y);
            x.after = resolve(GetRightOf(item), &Node::x);
            y.after = resolve(GetBelow(item), &Node::y);
            x.alignStart = resolve(GetAlignLeftWith(item), &Node::x);
            y.alignStart = resolve(GetAlignTopWith(item), &Node::y);
            x.alignEnd = resolve(GetAlignRightWith(item), &Node::x);
            y.alignEnd = resolve(GetAlignBottomWith(item), &Node::y);
            x.center = resolve(GetAlignHorizontalCenterWith(item), &Node::x);
            y.center = resolve(GetAlignVerticalCenterWith(item), &Node::y);
            if (expanded) return layout(available, measure, slots);
            x.panelStart = GetAlignLeftWithPanel(item);
            y.panelStart = GetAlignTopWithPanel(item);
            x.panelEnd = GetAlignRightWithPanel(item);
            y.panelEnd = GetAlignBottomWithPanel(item);
            x.panelCenter = GetAlignHorizontalCenterWithPanel(item);
            y.panelCenter = GetAlignVerticalCenterWithPanel(item);
        }

        auto visit = [&](auto&& recurse, Node& entry) -> void
        {
            if (entry.state == Node::State::Resolved) return;
            if (entry.state == Node::State::Pending)
                throw hresult_error(invalidConstraint, L"Circular dependency in RelativePanel.");
            entry.state = Node::State::Pending;
            for (auto dependency : entry.dependencies) recurse(recurse, *dependency);
            entry.x.constrain(limit.Width);
            entry.y.constrain(limit.Height);
            if (entry.index < slots.size())
                slots[entry.index].measure = { entry.x.start, entry.y.start, entry.x.length, entry.y.length };
            auto const& child = items[entry.index];
            if (measure) child.Measure({ std::max(0.f, entry.x.length), std::max(0.f, entry.y.length) });
            auto desired = child.DesiredSize();
            entry.x.arrange(desired.Width);
            entry.y.arrange(desired.Height);
            if (entry.index < slots.size())
                slots[entry.index].arrange = { entry.x.start, entry.y.start, entry.x.length, entry.y.length };
            entry.state = Node::State::Resolved;
        };
        for (auto& entry : graph) visit(visit, entry);

        Size result{};
        for (auto const& entry : graph)
        {
            if (measure)
            {
                result.Width = std::max(result.Width, Extent::measure(entry.x));
                result.Height = std::max(result.Height, Extent::measure(entry.y));
            }
            else items[entry.index].Arrange({ std::max(0.f, entry.x.start + float(p.Left)),
                std::max(0.f, entry.y.start + float(p.Top)), std::max(0.f, entry.x.length),
                std::max(0.f, entry.y.length) });
        }
        return measure ? Size{ result.Width + w, result.Height + h } : available;
    }

    Controls::BackgroundSizing RelativePanel::sizing() { return BackgroundSizing(); }

    Media::Brush RelativePanel::BorderBrushProtected() { return BorderBrush(); }

    void RelativePanel::BorderBrushProtected(Media::Brush const& value) { BorderBrush(value); }

    Xaml::Thickness RelativePanel::BorderThicknessProtected() { return BorderThickness(); }

    void RelativePanel::BorderThicknessProtected(Xaml::Thickness const& value) { BorderThickness(value); }

    Xaml::CornerRadius RelativePanel::CornerRadiusProtected() { return CornerRadius(); }

    void RelativePanel::CornerRadiusProtected(Xaml::CornerRadius const& value) { CornerRadius(value); }
}
