// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Popup/Popup.mux.h"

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
    }

    Popup::Rect Popup::place(Size available, Size extent)
    {
        auto mode = DesiredPlacement();
        auto target = PlacementTarget();
        auto matrix = world_transform();
        auto origin = matrix.TransformPoint({ 0, 0 });
        float x = origin.x, y = origin.y;
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        if (rtl) x -= extent.Width;
        if (target && target.XamlRoot() == XamlRoot() && mode != Mode::Auto)
        {
            auto anchor = node(target).absolute();
            auto entry = std::find_if(std::begin(placements), std::end(placements),
                [mode](auto const& item) { return item.mode == mode; });
            if (entry == std::end(placements)) throw hresult_invalid_argument();
            bool vertical = entry->vertical;
            bool after = entry->after != (rtl && !vertical);
            int align = rtl && vertical ? -entry->align : entry->align;
            float start = vertical ? anchor.Y : anchor.X;
            float end = start + (vertical ? anchor.Height : anchor.Width);
            float length = vertical ? extent.Height : extent.Width;
            float limit = vertical ? available.Height : available.Width;
            float cross = vertical ? anchor.X : anchor.Y;
            float span = vertical ? anchor.Width : anchor.Height;
            float width = vertical ? extent.Width : extent.Height;
            float bound = vertical ? available.Width : available.Height;
            if (IsConstrainedToRootBounds())
            {
                if (overflow(after ? start - length : end, length, limit) <
                    overflow(after ? end : start - length, length, limit)) after = !after;
                if (overflow(aligned(cross, span, width, -align), width, bound) <
                    overflow(aligned(cross, span, width, align), width, bound)) align = -align;
            }
            (vertical ? y : x) = after ? end : start - length;
            (vertical ? x : y) = aligned(cross, span, width, align);
            for (auto const& option : placements)
                if (option.vertical == vertical && option.after == (after != (rtl && !vertical)) &&
                    option.align == (rtl && vertical ? -align : align)) mode = option.mode;
        }
        x += float(HorizontalOffset()) * (rtl ? -1.f : 1.f);
        y += float(VerticalOffset());
        if (IsConstrainedToRootBounds() && target && mode != Mode::Auto)
        {
            x = std::clamp(x, 0.f, std::max(0.f, available.Width - extent.Width));
            y = std::clamp(y, 0.f, std::max(0.f, available.Height - extent.Height));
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

    void Popup::play_transition()
    {
        if (!std::exchange(animate, false) || !layer) return;
        auto transitions = ChildTransitions();
        if (!transitions) return;
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (!enabled) return;
        for (auto const& transition : transitions)
        {
            float x{}, y{};
            if (auto popup = transition.try_as<Media::Animation::PopupThemeTransition>())
            {
                x = float(popup.FromHorizontalOffset());
                y = float(popup.FromVerticalOffset());
            }
            else if (auto entrance = transition.try_as<Media::Animation::EntranceThemeTransition>())
            {
                x = float(entrance.FromHorizontalOffset());
                y = float(entrance.FromVerticalOffset());
            }
            else continue;
            auto compositor = layer.Compositor();
            auto easing = compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1.f });
            auto move = compositor.CreateVector3KeyFrameAnimation();
            move.Duration(std::chrono::milliseconds(250));
            move.InsertKeyFrame(0, { x, y, 0 });
            move.InsertKeyFrame(1, { 0, 0, 0 }, easing);
            layer.StartAnimation(L"Offset", move);
            auto fade = compositor.CreateScalarKeyFrameAnimation();
            fade.Duration(std::chrono::milliseconds(167));
            fade.InsertKeyFrame(0, 0);
            fade.InsertKeyFrame(1, float(Opacity()));
            layer.StartAnimation(L"Opacity", fade);
            break;
        }
    }

    void Popup::present(Surface& frame, Size size)
    {
        auto child = attached.get();
        auto root = XamlRoot();
        if (!child || !root || Visibility() != Xaml::Visibility::Visible) return;
        auto current = [&] { return IsOpen() && XamlRoot() == root && attached.get() == child; };
        auto available = IsConstrainedToRootBounds() || modal() ? size : Size{ INFINITY, INFINITY };
        child.Measure(available);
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
            play_transition();
            frame.container = layer;
        }
        struct Restore { Surface& frame; Container parent; ~Restore() { frame.container = parent; } } restore{ frame, original };
        node(child).draw(frame, Opacity());
    }
}
