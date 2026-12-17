// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingPanel/VirtualizingPanel.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/OrientedVirtualizingPanel/OrientedVirtualizingPanel.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    VirtualizingPanel::~VirtualizingPanel()
    {
        if (auto old = generator.get()) old.ItemsChanged(itemsToken);
    }

    Controls::ItemContainerGenerator VirtualizingPanel::ItemContainerGenerator()
    {
        auto owner = ItemLayout::owner_of(*this);
        auto value = owner ? owner.ItemContainerGenerator() : nullptr;
        auto previous = generator.get();
        if (value == previous) return value;
        if (previous) previous.ItemsChanged(itemsToken);
        generator = value;
        if (value)
            itemsToken = value.ItemsChanged([weak = get_weak()](Object const& sender, Args const& args)
            {
                auto target = weak.get();
                if (!target || !ItemLayout::owner_of(*target) || sender != target->generator.get()) return;
                using Action = Interop::NotifyCollectionChangedAction;
                if (args.Action() == int32_t(Action::Reset) && target->Children().Size())
                {
                    target->generator.get().RemoveAll();
                    target->overridable().OnClearChildren();
                }
                target->overridable().OnItemsChanged(sender, args);
                target->InvalidateMeasure();
            });
        return value;
    }

    void VirtualizingPanel::InsertInternalChild(int32_t index, Visual const& value)
    {
        if (index < 0) throw hresult_out_of_bounds();
        Children().InsertAt(uint32_t(index), value);
    }

    void VirtualizingPanel::RemoveInternalChildRange(int32_t index, int32_t range)
    {
        auto items = Panel::children();
        if (index < 0 || range < 0 || size_t(index) + size_t(range) > items.size()) throw hresult_out_of_bounds();
        if (!range) return;
        items.erase(items.begin() + index, items.begin() + index + range);
        Children().ReplaceAll(items);
    }

    void VirtualizingPanel::OnItemsChanged(Object const&, Args const&)
    {
        if (!measuring && !arranging) layout.slots.clear();
        InvalidateMeasure();
    }

    void VirtualizingPanel::OnClearChildren()
    {
        if (!measuring && !arranging) layout.slots.clear();
        layout.extent = {};
        layout.x = layout.y = 0;
        InvalidateMeasure();
    }

    void VirtualizingPanel::BringIndexIntoView(int32_t index)
    {
        auto owner = ItemLayout::owner_of(*this);
        if (index < 0 || uint32_t(index) >= (owner ? owner.Items().Size() : Children().Size()))
            throw hresult_out_of_bounds();
        layout.bring(index);
        InvalidateMeasure();
    }

    ItemLayout::Options VirtualizingPanel::options()
    {
        ItemLayout::Options result;
        result.vertical = axis() == Axis::Vertical;
        result.requiresScroll = true;
        result.buffer = 250;
        return result;
    }

    VirtualizingPanel::Size VirtualizingPanel::MeasureOverride(Size const& available)
    {
        ItemContainerGenerator();
        auto previous = layout.extent;
        auto viewport = layout.viewport;
        auto desired = layout.measure(*this, available, options());
        if (auto owner = scrollOwner.get(); owner && (layout.extent != previous || layout.viewport != viewport))
            owner.InvalidateScrollInfo();
        return desired;
    }

    VirtualizingPanel::Size VirtualizingPanel::ArrangeOverride(Size const& size)
    {
        auto result = layout.arrange(size);
        notify_snap_points();
        return result;
    }

    void VirtualizingPanel::CanHorizontallyScroll(bool value)
    {
        if (std::exchange(layout.canHorizontal, value) != value) InvalidateMeasure();
    }

    void VirtualizingPanel::CanVerticallyScroll(bool value)
    {
        if (std::exchange(layout.canVertical, value) != value) InvalidateMeasure();
    }

    VirtualizingPanel::Object VirtualizingPanel::ScrollOwner()
    {
        if (auto owner = scrollOwner.get()) return owner;
        return layout.external ? layout.viewer.get() : nullptr;
    }

    void VirtualizingPanel::ScrollOwner(Object const& value)
    {
        auto next = value ? value.as<Controls::ScrollViewer>() : nullptr;
        if (scrollOwner.get() == next) return;
        scrollOwner = next;
        layout.x = layout.y = 0;
        layout.extent = layout.viewport = {};
        InvalidateMeasure();
    }

    VirtualizingPanel::Rect VirtualizingPanel::MakeVisible(Visual const& visual, Rect const& rectangle)
    {
        if (!visual) throw hresult_invalid_argument();
        auto parent = visual;
        while (parent && parent != self()) parent = node(parent).visual_parent();
        if (!parent) throw hresult_invalid_argument();
        auto target = visual.TransformToVisual(self()).TransformBounds(rectangle);
        auto dx = layout.x, dy = layout.y;
        if (layout.external) { target.X -= dx; target.Y -= dy; }
        auto move = [](float start, float size, float viewport)
        {
            return start < 0 || size > viewport ? start : std::max(0.f, start + size - viewport);
        };
        SetHorizontalOffset(dx + move(target.X, target.Width, layout.viewport.Width));
        SetVerticalOffset(dy + move(target.Y, target.Height, layout.viewport.Height));
        target.X += dx - layout.x;
        target.Y += dy - layout.y;
        auto left = std::max(0.f, target.X), top = std::max(0.f, target.Y);
        return { left, top, std::max(0.f, std::min(target.X + target.Width, layout.viewport.Width) - left),
            std::max(0.f, std::min(target.Y + target.Height, layout.viewport.Height) - top) };
    }

    VirtualizingPanel::SnapPoints VirtualizingPanel::snap_points()
    {
        auto direction = axis();
        bool vertical = direction == Axis::Vertical;
        auto margin = Margin();
        SnapPoints result{ direction, regular(), float(vertical ? margin.Top : margin.Left),
            float(vertical ? margin.Bottom : margin.Right), layout.interval, {} };
        if (self().try_as<Primitives::CarouselPanel>())
        {
            if (layout.period > 0)
            {
                float next = layout.period * float(layout.loopIndex + 1);
                float separator = next - layout.interval / 2;
                float bottom = separator - layout.viewport.Height;
                if (layout.y + layout.viewport.Height > next - layout.interval) bottom += layout.period;
                result.leading = 0;
                result.lines = { { separator - 2 * layout.period, 0.f }, { separator - layout.period, 0.f },
                    { bottom, 0.f }, { bottom + layout.period, 0.f } };
            }
        }
        else if (!result.regular)
            for (auto const& slot : layout.slots)
                if (slot.index >= 0) result.lines.emplace_back(slot.rect.Y, slot.rect.Height);
        return result;
    }

    VirtualizingPanel::Points VirtualizingPanel::GetIrregularSnapPoints(Axis direction, Alignment alignment)
    {
        std::vector<float> points;
        if (direction == axis())
        {
            if (regular()) throw hresult_error(E_FAIL);
            queried = snap_points();
            for (auto [origin, length] : queried->lines)
            {
                float value = origin + queried->leading;
                if (alignment == Alignment::Center) value += length / 2;
                else if (alignment == Alignment::Far) value += length;
                else if (points.empty()) value = origin;
                points.push_back(value);
            }
        }
        return single_threaded_vector<float>(std::move(points)).GetView();
    }

    float VirtualizingPanel::GetRegularSnapPoints(Axis direction, Alignment alignment, float& offset)
    {
        offset = 0;
        if (direction != axis()) return 0;
        if (!regular()) throw hresult_error(E_FAIL);
        queried = snap_points();
        if (!layout.count) return 0;
        offset = alignment == Alignment::Far ? queried->trailing : queried->leading;
        if (alignment == Alignment::Center) offset += queried->interval / 2;
        return queried->interval;
    }

    void VirtualizingPanel::notify_snap_points()
    {
        if (!queried || *queried == snap_points()) return;
        bool vertical = queried->axis == Axis::Vertical;
        queried.reset();
        auto name = self().try_as<Primitives::CarouselPanel>() ?
            (vertical ? L"Microsoft.UI.Xaml.Controls.Primitives.CarouselPanel.VerticalSnapPointsChanged" :
                L"Microsoft.UI.Xaml.Controls.Primitives.CarouselPanel.HorizontalSnapPointsChanged") :
            (vertical ? L"Microsoft.UI.Xaml.Controls.Primitives.OrientedVirtualizingPanel.VerticalSnapPointsChanged" :
                L"Microsoft.UI.Xaml.Controls.Primitives.OrientedVirtualizingPanel.HorizontalSnapPointsChanged");
        if (has_handler(name))
            raise<winrt::Windows::Foundation::EventHandler<Object>>(name, self(), make<Xaml::implementation::RoutedEventArgs>());
    }

    void VirtualizingPanel::AddInternalChild(Visual const& value) { Children().Append(value); }

    bool VirtualizingPanel::CanVerticallyScroll() { return layout.canVertical; }

    bool VirtualizingPanel::CanHorizontallyScroll() { return layout.canHorizontal; }

    double VirtualizingPanel::ExtentWidth() { return layout.extent.Width; }

    double VirtualizingPanel::ExtentHeight() { return layout.extent.Height; }

    double VirtualizingPanel::ViewportWidth() { return layout.viewport.Width; }

    double VirtualizingPanel::ViewportHeight() { return layout.viewport.Height; }

    double VirtualizingPanel::HorizontalOffset() { return layout.x; }

    double VirtualizingPanel::VerticalOffset() { return layout.y; }

    void VirtualizingPanel::SetHorizontalOffset(double value) { layout.set_offset(*this, true, value); }

    void VirtualizingPanel::SetVerticalOffset(double value) { layout.set_offset(*this, false, value); }

    void VirtualizingPanel::LineUp() { SetVerticalOffset(VerticalOffset() - 16); }

    void VirtualizingPanel::LineDown() { SetVerticalOffset(VerticalOffset() + 16); }

    void VirtualizingPanel::LineLeft() { SetHorizontalOffset(HorizontalOffset() - 16); }

    void VirtualizingPanel::LineRight() { SetHorizontalOffset(HorizontalOffset() + 16); }

    void VirtualizingPanel::PageUp() { SetVerticalOffset(VerticalOffset() - ViewportHeight()); }

    void VirtualizingPanel::PageDown() { SetVerticalOffset(VerticalOffset() + ViewportHeight()); }

    void VirtualizingPanel::PageLeft() { SetHorizontalOffset(HorizontalOffset() - ViewportWidth()); }

    void VirtualizingPanel::PageRight() { SetHorizontalOffset(HorizontalOffset() + ViewportWidth()); }

    void VirtualizingPanel::MouseWheelUp() { SetVerticalOffset(VerticalOffset() - 48); }

    void VirtualizingPanel::MouseWheelDown() { SetVerticalOffset(VerticalOffset() + 48); }

    void VirtualizingPanel::MouseWheelLeft() { SetHorizontalOffset(HorizontalOffset() - 48); }

    void VirtualizingPanel::MouseWheelRight() { SetHorizontalOffset(HorizontalOffset() + 48); }

    bool VirtualizingPanel::AreHorizontalSnapPointsRegular() { return axis() == Axis::Horizontal && regular(); }

    bool VirtualizingPanel::AreVerticalSnapPointsRegular() { return axis() == Axis::Vertical && regular(); }

    VirtualizingPanel::Axis VirtualizingPanel::axis() { return Axis::Vertical; }

    bool VirtualizingPanel::regular() { return true; }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_VIRTUALIZINGPANEL
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/OrientedVirtualizingPanel/OrientedVirtualizingPanel.cpp"
#undef WINUI_XAML_VIRTUALIZINGPANEL
}
