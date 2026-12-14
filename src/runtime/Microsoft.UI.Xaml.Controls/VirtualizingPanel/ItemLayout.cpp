// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/VirtualizingPanel/ItemLayout.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WrapGrid/WrapLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemLayout::~ItemLayout()
    {
        if (auto source = observed.get()) source.VectorChanged(changedToken);
    }

    Controls::ItemsControl ItemLayout::owner_of(Panel& panel)
    {
        auto target = panel.self();
        auto owner = Controls::ItemsControl::GetItemsOwner(target);
        if (!owner) owner = panel.templatedParent.get().try_as<Controls::ItemsControl>();
        if (owner && owner.ItemsPanelRoot() == target) return owner;
        // A ComboBox can present its panel in a separate flyout visual tree.
        if (auto host = panel.host())
            for (auto const& overlay : host->overlays)
                if (auto control = overlay.flyout.Target().try_as<Controls::ItemsControl>();
                    control && control.ItemsPanelRoot() == target) return control;
        return nullptr;
    }

    void ItemLayout::reset_sizes()
    {
        sizes.clear();
        estimate = 0;
    }

    void ItemLayout::watch(Controls::ItemCollection const& items, Panel& panel)
    {
        auto old = observed.get();
        if (items == old) return;
        if (old) old.VectorChanged(changedToken);
        reset_sizes();
        observed = items;
        changed = true;
        if (items)
            changedToken = items.VectorChanged([this, weak = panel.get_weak()](auto const&, auto const&)
            {
                if (auto target = weak.get())
                {
                    changed = true;
                    target->InvalidateMeasure();
                }
            });
    }

    namespace
    {
        using Size = ItemLayout::Size;
        using Rect = ItemLayout::Rect;
        using Visual = ItemLayout::Visual;

        // The scrolling coordinate is the Y coordinate in oriented space.
        struct Axes
        {
            bool vertical;
            Size size(Size s) const { return vertical ? s : Size{ s.Height, s.Width }; }
            Rect rect(Rect r) const { return vertical ? r : Rect{ r.Y, r.X, r.Height, r.Width }; }
            Xaml::Thickness padding(Xaml::Thickness p) const
            {
                return vertical ? p : Xaml::Thickness{ p.Top, p.Left, p.Bottom, p.Right };
            }
        };

        struct Group
        {
            int32_t first{}, count{};
            Visual header{ nullptr };
        };

        // One pass owns temporary strong references. Only weak visual handles
        // and cell measurements survive in the panel between layout passes.
        struct Containers
        {
            Panel& panel;
            Controls::ItemsControl owner;
            Controls::ItemContainerGenerator generator{ nullptr };
            std::map<int32_t, Visual> realized;
            std::vector<Group> groups;
            std::set<int32_t> needed;
            ItemLayout::Visuals original;
            int32_t count{};

            Containers(Panel& target, Controls::ItemsControl const& source)
                : panel(target), owner(source), original(target.Panel::children())
            {
                if (!owner)
                {
                    count = int32_t(original.size());
                    for (int32_t i = 0; i < count; ++i) realized.emplace(i, original[i]);
                }
                else
                {
                    generator = owner.ItemContainerGenerator();
                    count = int32_t(owner.Items().Size());
                    std::vector<Visual> headers;
                    int32_t i{};
                    for (auto const& item : original)
                    {
                        auto index = owner.ContainerFromIndex(i) == item ? i : owner.IndexFromContainer(item);
                        if (index >= 0)
                        {
                            realized.emplace(index, item);
                            i = index + 1;
                        }
                        else headers.push_back(item);
                    }
                    auto view = owner.ItemsSource().try_as<Data::ICollectionView>();
                    auto collection = view ? view.CollectionGroups() : nullptr;
                    if (collection)
                    {
                        int32_t first{};
                        size_t header{};
                        for (auto const& entry : collection)
                        {
                            auto group = entry.as<Data::ICollectionViewGroup>();
                            auto length = std::min(count - first, int32_t(group.GroupItems().Size()));
                            if (!length)
                            {
                                Controls::GroupStyle style{ nullptr };
                                if (auto selector = owner.GroupStyleSelector()) style = selector.SelectGroupStyle(group.Group(), 0);
                                if (!style && owner.GroupStyle().Size()) style = owner.GroupStyle().GetAt(0);
                                if (style && style.HidesIfEmpty()) continue;
                            }
                            groups.push_back({ first, length, header < headers.size() ? headers[header++] : nullptr });
                            first += length;
                        }
                        if (first < count) groups.push_back({ first, count - first });
                    }
                }
                if (groups.empty()) groups.push_back({ 0, count });
            }

            Visual get(int32_t index)
            {
                if (auto it = realized.find(index); it != realized.end()) return it->second;
                bool fresh{};
                auto position = generator.GeneratorPositionFromIndex(index);
                generator.StartAt(position, Primitives::GeneratorDirection::Forward, true);
                Xaml::DependencyObject container{ nullptr };
                try { container = generator.GenerateNext(fresh); }
                catch (...) { generator.Stop(); throw; }
                generator.Stop();
                // ChoosingItemContainer may synchronously replace the source.
                if (!container || owner.ContainerFromIndex(index) != container) return nullptr;
                if (fresh) generator.PrepareItemContainer(container);
                auto item = container.as<Visual>();
                realized.emplace(index, item);
                return item;
            }

            void publish(ItemLayout::Options const& options, bool const& changed, std::vector<weak_ref<Visual>>& retained)
            {
                if (!owner || changed) return;
                // Keep the focused container even if only a descendant owns focus.
                std::set<Visual> focusPath;
                if (auto host = panel.host())
                    for (auto focus = host->focused.get(); focus && focus != panel.self(); focus = Panel::node(focus).visual_parent())
                        focusPath.insert(focus);

                std::vector<int32_t> expired;
                for (auto const& [index, item] : realized)
                {
                    if (needed.contains(index)) continue;
                    if (focusPath.contains(item) ||
                        (options.cancelCleanup && options.cancelCleanup(owner.ItemFromContainer(item), item)))
                    {
                        needed.insert(index);
                        retained.emplace_back(item);
                    }
                    else expired.push_back(index);
                    if (changed) return;
                }

                ItemLayout::Visuals children;
                for (auto const& group : groups)
                {
                    if (group.header) children.push_back(group.header);
                    auto it = needed.lower_bound(group.first);
                    for (; it != needed.end() && *it < group.first + group.count; ++it)
                        children.push_back(realized.at(*it));
                }
                if (children != original) panel.Children().ReplaceAll(children);
                if (changed) return;

                // Releasing runs in reverse order preserves generator positions.
                // Do not retain an entire pre-populated source in the recycle pool.
                int32_t budget = options.recycle ? int32_t(needed.size()) : 0;
                while (!expired.empty() && !changed)
                {
                    auto last = expired.back();
                    int32_t first = last;
                    expired.pop_back();
                    while (!expired.empty() && expired.back() == first - 1)
                    {
                        --first;
                        expired.pop_back();
                    }
                    auto position = generator.GeneratorPositionFromIndex(first);
                    int32_t length = last - first + 1;
                    int32_t reuse = std::min(budget, length);
                    if (reuse) generator.Recycle(position, reuse);
                    budget -= reuse;
                    if (!changed && length > reuse) generator.Remove(position, length - reuse);
                }
            }
        };
    }

    void ItemLayout::set_offset(Panel& panel, bool horizontal, double value)
    {
        if (std::isnan(value)) throw hresult_invalid_argument();
        auto maximum = horizontal ? extent.Width - viewport.Width : extent.Height - viewport.Height;
        auto offset = float(std::clamp(value, 0., double(std::max(maximum, 0.f))));
        auto& current = horizontal ? x : y;
        if (current == offset) return;
        if (auto scroll = viewer.get(); scroll && external)
        {
            auto scale = scroll.ZoomFactor();
            auto delta = double(offset - current) * scale;
            if (horizontal) scroll.ScrollToHorizontalOffset(scroll.HorizontalOffset() + delta);
            else scroll.ScrollToVerticalOffset(scroll.VerticalOffset() + delta);
        }
        current = offset;
        panel.InvalidateMeasure();
    }

    void ItemLayout::bring(int32_t index)
    {
        if (index < 0) throw hresult_out_of_bounds();
        requested = index;
    }

    ItemLayout::Size ItemLayout::measure(Panel& panel, Size available, Options const& options)
    {
        auto source = owner_of(panel);
        auto items = source ? source.Items() : nullptr;
        watch(items, panel);
        Containers containers(panel, source);
        auto oldCount = count;
        auto previousFirst = firstVisible;
        auto previousLast = lastVisible;
        bool rotated = initialized && vertical != options.vertical;
        auto oldOffset = vertical ? y : x;
        count = containers.count;
        vertical = options.vertical;
        wrapping = options.wrap;
        horizontalAlignment = options.horizontal;
        verticalAlignment = options.verticalAlignment;
        Axes axes{ vertical };
        auto limit = axes.size(available);
        bool updated = std::exchange(changed, false) || count != oldCount;
        if (updated || rotated || limit.Width != previousLimit.Width) reset_sizes();
        previousLimit = limit;

        // ScrollViewer measures its content with infinity along a scrolling
        // axis and translates it during arrange. Keep panel coordinates local.
        external = false;
        auto window = Rect{ x, y, available.Width, available.Height };
        float leading{};
        for (auto parent = panel.visual_parent(); parent; parent = Panel::node(parent).visual_parent())
        {
            if (auto scroll = parent.try_as<Controls::ScrollViewer>())
            {
                viewer = scroll;
                external = true;
                window = get_self<ScrollViewer>(scroll)->viewport;
                break;
            }
            if (auto presenter = parent.try_as<Controls::ItemsPresenter>())
            {
                auto padding = axes.padding(presenter.Padding());
                leading += float(padding.Top);
                auto parts = Panel::node(parent).children();
                if (!parts.empty() && parts.front() != panel.self())
                    leading += axes.size(parts.front().DesiredSize()).Height;
            }
            if (parent == source) break;
        }
        if (external)
        {
            x = window.X;
            y = window.Y;
        }
        viewport = { window.Width, window.Height };
        auto visible = axes.size(viewport);
        if (wrapping && !std::isfinite(limit.Width)) limit.Width = visible.Width;
        auto& offset = vertical ? y : x;
        virtualizing = source && std::isfinite(visible.Height) &&
            (external || (vertical ? canVertical : canHorizontal) || !options.requiresScroll);
        if (!external) leading = 0;
        auto start = offset - leading;
        auto finish = start + visible.Height;
        auto pad = axes.padding(options.padding);
        trailing = float(pad.Right);
        auto crossPad = float(pad.Left + pad.Right);
        auto space = std::max(0.f, limit.Width - crossPad);
        auto cell = axes.size(options.cell);
        if (count && ((wrapping && (std::isnan(cell.Width) || std::isnan(cell.Height))) ||
            (!wrapping && estimate <= 0 && virtualizing)))
        {
            auto it = sizes.find(0);
            if (it == sizes.end() || (wrapping && containers.realized.contains(0)))
            {
                auto first = containers.get(0);
                if (!first || changed) { panel.InvalidateMeasure(); return extent; }
                first.Measure(axes.size({ std::isnan(cell.Width) ? space : cell.Width,
                    std::isnan(cell.Height) ? INFINITY : cell.Height }));
                if (changed) { panel.InvalidateMeasure(); return extent; }
                it = sizes.insert_or_assign(0, axes.size(first.DesiredSize())).first;
            }
            if (std::isnan(cell.Width)) cell.Width = it->second.Width;
            if (std::isnan(cell.Height)) cell.Height = it->second.Height;
            estimate = it->second.Height;
        }

        interval = count ? (wrapping ? cell.Height : estimate) : 0;
        auto stride = std::max(1.f, interval);
        perLine = wrapping ? int32_t(wrap::capacity(space, cell.Width, count, options.maximum)) : 1;
        firstVisible = lastVisible = firstCache = lastCache = -1;
        slots.clear();
        retained.clear();
        float length{}, breadth{};
        // A touch-opened ComboBox scrolls through copies of one logical
        // list, separated by an empty item. Keep at most one container per
        // source item, including when the viewport straddles the separator.
        if (options.loop && virtualizing && count > 0 && containers.groups.size() == 1 &&
            !containers.groups.front().header && float(count) * stride > visible.Height)
        {
            constexpr int32_t middle = 200, copies = middle * 2 + 1;
            auto oldPeriod = period;
            period = stride * (float(count) + 1);
            for (auto const& item : sizes) period += item.second.Height - stride;
            if (oldPeriod == 0 || updated)
            {
                float selected = float(std::max(options.selected, 0)) * stride;
                y = float(middle) * period + selected;
                offsetPending = external;
            }
            else if (period != oldPeriod)
            {
                y += std::floor(y / oldPeriod) * (period - oldPeriod);
                offsetPending = external;
            }
            loopIndex = int32_t(std::clamp(std::floor(y / period), 0.f, float(copies - 1)));
            auto bringIndex = std::exchange(requested, -1);
            if (bringIndex >= 0 && bringIndex < count)
            {
                y = float(loopIndex) * period + float(bringIndex) * stride;
                offsetPending = external;
            }
            auto local = y - float(loopIndex) * period;
            int32_t index{};
            float origin{};
            for (auto const& [known, size] : sizes)
            {
                auto edge = origin + float(known - index) * stride;
                if (edge + size.Height > local) break;
                origin = edge + size.Height;
                index = known + 1;
            }
            auto skip = int32_t(std::clamp(std::floor(double(local - origin) / stride), 0., double(count - index)));
            index += skip;
            origin += float(loopIndex) * period + float(skip) * stride;
            auto measureItem = [&](int32_t current, float position, bool reverse)
            {
                if (current == count) return stride;
                auto child = containers.get(current);
                if (!child || changed) { changed = true; return stride; }
                child.Measure({ limit.Width, INFINITY });
                auto desired = child.DesiredSize();
                sizes[current] = desired;
                containers.needed.insert(current);
                if (reverse) position -= desired.Height;
                slots.push_back({ make_weak(child), current, { 0, position, desired.Width, desired.Height } });
                breadth = std::max(breadth, desired.Width);
                return desired.Height;
            };
            int32_t current = index;
            float forward = origin;
            while (forward < y + visible.Height + options.buffer && !changed && !containers.needed.contains(current))
            {
                forward += measureItem(current, forward, false);
                current = current == count ? 0 : current + 1;
            }
            current = index == 0 ? count : index - 1;
            float backward = origin;
            while (backward > y - options.buffer && !changed && !containers.needed.contains(current))
            {
                backward -= measureItem(current, backward, true);
                current = current == 0 ? count : current - 1;
            }
            std::sort(slots.begin(), slots.end(), [](auto const& a, auto const& b) { return a.rect.Y < b.rect.Y; });
            extent = { std::max(breadth, oldPeriod ? extent.Width : 0.f), period * float(copies) };
            containers.publish(options, changed, retained);
            initialized = true;
            if (changed || oldPeriod != period) panel.InvalidateMeasure();
            if (!std::isfinite(viewport.Width)) viewport.Width = extent.Width;
            return extent;
        }
        period = 0;
        offsetPending = false;
        auto anchorIndex = std::exchange(requested, -1);
        auto delta = 0.f;
        if (anchorIndex < 0 && rotated) anchorIndex = previousFirst;
        else if (anchorIndex < 0 && updated && items && previousFirst >= 0)
        {
            if (options.updating == Mode::KeepItemsInView)
            {
                uint32_t index{};
                if (items.IndexOf(anchor.get(), index))
                {
                    anchorIndex = int32_t(index);
                    delta = anchorDelta;
                }
            }
            else if (options.updating == Mode::KeepLastItemInView && previousLast == oldCount - 1)
            {
                anchorIndex = count - 1;
                delta = stride - visible.Height;
            }
        }
        if (anchorIndex >= 0 && anchorIndex < count && virtualizing)
        {
            auto position = leading + float(pad.Top) + float(anchorIndex / perLine) * stride;
            if (updated || rotated) start = position + delta - leading;
            else if (position < offset) start = position - leading;
            else if (position + stride > finish + leading) start = position + stride - visible.Height - leading;
            start = std::max(-leading, start);
            finish = start + visible.Height;
        }

        localStart = start;
        auto extra = options.buffer + options.cache * visible.Height / 2;
        // WrapGrid keeps three lines before the viewport and four after it.
        bool lineCache = options.requiresScroll && wrapping;
        auto lower = virtualizing ? start - (lineCache ? 3 * stride : extra) : -INFINITY;
        auto upper = virtualizing ? finish + (lineCache ? 4 * stride : extra) : INFINITY;
        int32_t measured{};
        for (auto const& group : containers.groups)
        {
            if (changed) break;
            float cross = float(pad.Left);
            float along = length + float(pad.Top);
            float headerSize{}, headerBreadth{};
            auto headerIndex = slots.size();
            bool inlineHeader = vertical == (options.placement == Primitives::GroupHeaderPlacement::Top);
            if (group.header)
            {
                group.header.Measure(axes.size({ space, INFINITY }));
                auto header = axes.size(group.header.DesiredSize());
                headerSize = header.Height;
                headerBreadth = header.Width;
                slots.push_back({ make_weak(group.header), -1,
                    { cross, along, inlineHeader && std::isfinite(space) ? space : header.Width, header.Height },
                    0, options.sticky && inlineHeader });
                if (inlineHeader) along += header.Height;
                else cross += header.Width;
            }
            auto across = std::max(0.f, space - (inlineHeader ? 0.f : headerBreadth));
            auto columns = wrapping ? int32_t(wrap::capacity(across, cell.Width, group.count, options.maximum)) : 1;
            auto lines = group.count ? (group.count - 1) / columns + 1 : 0;
            float groupWidth = wrapping && group.count ? float(columns) * cell.Width : 0;
            int32_t row{};
            while (row < lines && !changed)
            {
                int32_t index = group.first + row * columns;
                auto known = sizes.lower_bound(index);
                // Skip entire unmeasured runs without touching their containers.
                int32_t unknown = wrapping || known == sizes.end() ? lines - row :
                    std::min(lines - row, known->first - index);
                if (unknown > 0 && (along >= upper || along + stride <= lower))
                {
                    int32_t skip = along >= upper ? unknown :
                        int32_t(std::clamp(std::floor(double(lower - along) / stride), 0., double(unknown)));
                    if (skip)
                    {
                        along += float(skip) * (wrapping ? cell.Height : stride);
                        row += skip;
                        continue;
                    }
                }
                float depth = wrapping ? cell.Height : known != sizes.end() && known->first == index ?
                    known->second.Height : stride;
                if (along < upper && (along + depth > lower || (!depth && along >= lower)))
                {
                    auto end = std::min(columns, group.count - row * columns);
                    for (int32_t column = 0; column < end && !changed; ++column)
                    {
                        int32_t current = index + column;
                        auto child = containers.get(current);
                        if (!child || changed) { changed = true; break; }
                        child.Measure(axes.size(wrapping ? cell : Size{ across, INFINITY }));
                        auto desired = axes.size(child.DesiredSize());
                        if (!wrapping)
                        {
                            sizes[current] = desired;
                            depth = desired.Height;
                            ++measured;
                            groupWidth = std::max(groupWidth, desired.Width);
                        }
                        float position = cross + (wrapping ? float(column) * cell.Width : 0);
                        auto width = wrapping ? cell.Width : std::isfinite(across) ? across : desired.Width;
                        slots.push_back({ make_weak(child), current, { position, along, width, depth } });
                        containers.needed.insert(current);
                        if (firstCache < 0) firstCache = current;
                        lastCache = current;
                        if (along < finish && along + depth > start)
                        {
                            if (firstVisible < 0)
                            {
                                firstVisible = current;
                                anchorDelta = start - along;
                            }
                            lastVisible = current;
                        }
                    }
                }
                else if (!wrapping && known != sizes.end() && known->first == index)
                    groupWidth = std::max(groupWidth, known->second.Width);
                along += depth;
                ++row;
            }
            if (group.header)
            {
                if (!inlineHeader) along = std::max(along, length + float(pad.Top) + headerSize);
                slots[headerIndex].groupEnd = along;
                groupWidth = inlineHeader ? std::max(groupWidth, headerBreadth) : groupWidth + headerBreadth;
            }
            breadth = std::max(breadth, groupWidth + crossPad);
            length = along + float(pad.Bottom);
        }
        if (changed)
        {
            panel.InvalidateMeasure();
            return extent;
        }
        if (measured)
        {
            double total{};
            for (auto const& known : sizes) total += known.second.Height;
            estimate = float(total / double(sizes.size()));
            interval = sizes.empty() ? estimate : sizes.begin()->second.Height;
        }
        if (!count && !containers.groups.front().header) length = breadth = 0;
        extent = axes.size({ breadth, length });
        if (anchorIndex >= 0 && anchorIndex < count && virtualizing)
        {
            // Refine estimates with the measured anchor, including intervening
            // headers and non-uniform item sizes. The parent still has its old
            // extent during measure, so publish its new offset during arrange.
            for (auto const& slot : slots)
                if (slot.index == anchorIndex)
                {
                    auto const& r = slot.rect;
                    if (updated && options.updating == Mode::KeepLastItemInView && anchorIndex == count - 1)
                        start = r.Y + r.Height - visible.Height;
                    else if (updated || rotated) start = r.Y + delta;
                    else if (r.Y < start) start = r.Y;
                    else if (r.Y + r.Height > start + visible.Height) start = r.Y + r.Height - visible.Height;
                    break;
                }
            auto target = std::clamp(start + leading, 0.f, std::max(0.f, length + leading - visible.Height));
            if (external)
            {
                offsetPending = target != offset;
                offset = target;
            }
            else set_offset(panel, !vertical, target);
            localStart = offset - leading;
        }
        if (virtualizing && offset > std::max(0.f, length + leading - visible.Height) && !external)
            set_offset(panel, !vertical, length - visible.Height);
        direction = !initialized || offset == oldOffset ? Direction::None :
            offset > oldOffset ? Direction::Forward : Direction::Backward;
        initialized = true;
        if (items && firstVisible >= 0 && !changed) anchor.set(items.GetAt(firstVisible));
        else anchor.set(nullptr);
        containers.publish(options, changed, retained);
        if (changed) panel.InvalidateMeasure();
        if (virtualizing && measured > 0 && std::max(1.f, estimate) != stride && sizes.size() < size_t(count))
            panel.InvalidateMeasure();
        if (!std::isfinite(viewport.Width)) viewport.Width = extent.Width;
        if (!std::isfinite(viewport.Height)) viewport.Height = extent.Height;
        return extent;
    }

    ItemLayout::Size ItemLayout::arrange(Size size)
    {
        Axes axes{ vertical };
        if (std::exchange(offsetPending, false))
            if (auto scroll = viewer.get())
            {
                if (vertical) scroll.ScrollToVerticalOffset(double(y) * scroll.ZoomFactor());
                else scroll.ScrollToHorizontalOffset(double(x) * scroll.ZoomFactor());
            }
        if (changed) return size;
        // A canceled cleanup or a retained focus path must not leave the
        // previous slot painted over a newly realized item.
        for (auto const& weak : retained)
        {
            if (changed) return size;
            if (auto item = weak.get()) item.Arrange({ 50000, 50000, 0, 0 });
        }
        auto finalSize = axes.size(size);
        auto required = axes.size(extent);
        int32_t lines = count ? (count - 1) / perLine + 1 : 0;
        wrap::Alignment dx(horizontalAlignment, size.Width, extent.Width, vertical ? perLine : lines);
        wrap::Alignment dy(verticalAlignment, size.Height, extent.Height, vertical ? lines : perLine);
        for (auto const& slot : slots)
        {
            if (changed) return size;
            auto child = slot.element.get();
            if (!child) continue;
            auto r = slot.rect;
            if (slot.sticky)
                r.Y = std::clamp(localStart, r.Y, std::max(r.Y, slot.groupEnd - r.Height));
            if (!wrapping && slot.index >= 0)
                r.Width = std::max(0.f, std::max(finalSize.Width, required.Width) - r.X - trailing);
            auto rect = axes.rect(r);
            if (wrapping && slot.index >= 0)
            {
                int32_t row = slot.index / perLine, column = slot.index % perLine;
                rect.X += dx.offset(vertical ? column : row);
                rect.Y += dy.offset(vertical ? row : column);
            }
            if (!external)
            {
                rect.X -= x;
                rect.Y -= y;
            }
            child.Arrange(rect);
        }
        return size;
    }

    ItemLayout::Visuals ItemLayout::paint_order(Visuals children) const
    {
        std::set<Visual> headers;
        for (auto const& slot : slots)
            if (slot.sticky)
                if (auto header = slot.element.get()) headers.insert(header);
        if (!headers.empty())
            std::stable_partition(children.begin(), children.end(), [&](auto const& item) { return !headers.contains(item); });
        return children;
    }
}
