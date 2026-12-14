// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    namespace
    {
        using Mode = PopupPlacementMode;
        struct Placement
        {
            Mode mode;
            bool vertical;
            bool after;
            int align; // -1 near edge, 0 centered, 1 far edge
        };

        constexpr Placement placements[]{
            { Mode::Top, true, false, 0 }, { Mode::Bottom, true, true, 0 },
            { Mode::Left, false, false, 0 }, { Mode::Right, false, true, 0 },
            { Mode::TopEdgeAlignedLeft, true, false, -1 }, { Mode::TopEdgeAlignedRight, true, false, 1 },
            { Mode::BottomEdgeAlignedLeft, true, true, -1 }, { Mode::BottomEdgeAlignedRight, true, true, 1 },
            { Mode::LeftEdgeAlignedTop, false, false, -1 }, { Mode::LeftEdgeAlignedBottom, false, false, 1 },
            { Mode::RightEdgeAlignedTop, false, true, -1 }, { Mode::RightEdgeAlignedBottom, false, true, 1 }
        };

        float aligned(float origin, float extent, float length, int align)
        {
            return origin + (extent - length) * (align + 1) * .5f;
        }

        float overflow(float start, float length, float limit)
        {
            return std::max(0.f, -start) + std::max(0.f, start + length - limit);
        }

        Rect placement_area(Popup& popup, Size size)
        {
            if (popup.IsConstrainedToRootBounds() || popup.modal()) return { 0, 0, size.Width, size.Height };
            auto root = popup.XamlRoot();
            auto target = popup.PlacementTarget();
            Point point{};
            if (target && target.XamlRoot() == root && popup.DesiredPlacement() != Mode::Auto)
            {
                auto anchor = popup.node(target).absolute();
                point = { anchor.X + anchor.Width / 2, anchor.Y + anchor.Height / 2 };
            }
            else
            {
                auto origin = popup.world_transform().TransformPoint({ 0, 0 });
                float sign = popup.FlowDirection() == Xaml::FlowDirection::RightToLeft ? -1.f : 1.f;
                point = { origin.x + sign * float(popup.HorizontalOffset()), origin.y + float(popup.VerticalOffset()) };
            }
            return get_self<Xaml::implementation::XamlRoot>(root)->popup_area(point);
        }
    }

    Popup::Rect Popup::place(Size available, Size extent)
    {
        auto mode = DesiredPlacement();
        auto target = PlacementTarget();
        auto matrix = world_transform();
        auto origin = matrix.TransformPoint({ 0, 0 });
        auto area = placement_area(*this, available);
        float x = origin.x, y = origin.y;
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        if (rtl) x -= extent.Width;
        if (target && target.XamlRoot() == XamlRoot() && mode != Mode::Auto)
        {
            auto anchor = node(target).absolute();
            // Work in coordinates relative to the selected monitor's available
            // area. Its origin can lie outside the window on either axis.
            anchor.X -= area.X;
            anchor.Y -= area.Y;
            auto entry = std::find_if(std::begin(placements), std::end(placements),
                [mode](auto const& item) { return item.mode == mode; });
            if (entry == std::end(placements)) throw hresult_invalid_argument();
            bool vertical = entry->vertical;
            bool after = entry->after != (rtl && !vertical);
            int align = rtl && vertical ? -entry->align : entry->align;
            float start = vertical ? anchor.Y : anchor.X;
            float end = start + (vertical ? anchor.Height : anchor.Width);
            float length = vertical ? extent.Height : extent.Width;
            float limit = vertical ? area.Height : area.Width;
            float cross = vertical ? anchor.X : anchor.Y;
            float span = vertical ? anchor.Width : anchor.Height;
            float width = vertical ? extent.Width : extent.Height;
            float bound = vertical ? area.Width : area.Height;
            if (overflow(after ? start - length : end, length, limit) <
                overflow(after ? end : start - length, length, limit)) after = !after;
            if (overflow(aligned(cross, span, width, -align), width, bound) <
                overflow(aligned(cross, span, width, align), width, bound)) align = -align;
            (vertical ? y : x) = after ? end : start - length;
            (vertical ? x : y) = aligned(cross, span, width, align);
            x += area.X;
            y += area.Y;
            for (auto const& option : placements)
                if (option.vertical == vertical && option.after == (after != (rtl && !vertical)) &&
                    option.align == (rtl && vertical ? -align : align)) mode = option.mode;
        }
        x += float(HorizontalOffset()) * (rtl ? -1.f : 1.f);
        y += float(VerticalOffset());
        if ((target && mode != Mode::Auto) || (!IsConstrainedToRootBounds() && !modal()))
        {
            x = std::clamp(x, area.X, area.X + std::max(0.f, area.Width - extent.Width));
            y = std::clamp(y, area.Y, area.Y + std::max(0.f, area.Height - extent.Height));
        }
        if (actual != mode)
        {
            actual = mode;
            raise<winrt::Windows::Foundation::EventHandler<Object>>(
                L"Microsoft.UI.Xaml.Controls.Primitives.Popup.ActualPlacementChanged", self(), Object{ nullptr });
        }
        if (matrix.Invert())
        {
            auto local = matrix.TransformPoint({ x, y });
            x = local.x;
            y = local.y;
        }
        return { x, y, extent.Width, extent.Height };
    }

    void Popup::present(Surface& frame, Size size)
    {
        auto child = attached.get();
        auto root = XamlRoot();
        if (!child || !root || Visibility() != Xaml::Visibility::Visible) return;
        auto current = [&] { return IsOpen() && XamlRoot() == root && attached.get() == child; };
        auto area = placement_area(*this, size);
        child.Measure({ area.Width, area.Height });
        if (!current()) return;
        auto slot = place(size, modal() ? size : child.DesiredSize());
        if (!current()) return;
        child.Arrange(slot);
        if (!current()) return;
        if (drawSmoke || (IsLightDismissEnabled() && LightDismissOverlayMode() == Controls::LightDismissOverlayMode::On))
        {
            Media::Brush brush{ nullptr };
            if (auto value = resource(modal() ? L"ContentDialogSmokeFill" : L"PopupLightDismissOverlayBackground"))
                brush = value->try_as<Media::Brush>();
            if (!brush) brush = Media::SolidColorBrush(winrt::Windows::UI::Color{ 82, 0, 0, 0 });
            frame.fill({ 0, 0, size.Width, size.Height }, brush, 1);
        }
        auto original = frame.container;
        auto parent = original;
        if (parent && !IsConstrainedToRootBounds())
        {
            parent = window_parent(node(child).absolute());
            if (!parent || !current()) return;
        }
        if (parent)
        {
            if (!layer) layer = parent.Compositor().CreateContainerVisual();
            if (auto old = layer.Parent()) old.Children().Remove(layer);
            layer.Children().RemoveAll();
            layer.Size({ size.Width, size.Height });
            auto matrix = world_transform();
            layer.TransformMatrix({ matrix._11, matrix._12, 0, 0, matrix._21, matrix._22, 0, 0,
                0, 0, 1, 0, matrix._31, matrix._32, 0, 1 });
            layer.Opacity(float(Opacity()));
            place_backdrop(layer, node(child).bounds);
            if (!current()) return;
            parent.Children().InsertAtTop(layer);
            frame.container = layer;
        }
        struct Restore { Surface& frame; Container parent; ~Restore() { frame.container = parent; } } restore{ frame, original };
        node(child).draw(frame, Opacity());
    }
}
