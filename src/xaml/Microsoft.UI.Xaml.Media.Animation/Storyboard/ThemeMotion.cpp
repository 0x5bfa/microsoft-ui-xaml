// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/Transform/Transform.h"
#include "ThemeMotion.h"
#include "core/diagnostics/XamlEtw.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    using Element = Xaml::UIElement;
    using Direction = Xaml::Controls::Primitives::AnimationDirection;
    using Transform = Xaml::Media::implementation::Transform;

    static std::pair<double, double> displacement(Direction direction, double amount)
    {
        switch (direction)
        {
        case Direction::Top: return { 0, -amount };
        case Direction::Bottom: return { 0, amount };
        case Direction::Left: return { -amount, 0 };
        default: return { amount, 0 };
        }
    }

    std::optional<std::vector<Motion>> theme_motion(Animation::Timeline const& item, Xaml::FrameworkElement const& scope,
        Xaml::DependencyObject const& inherited, bool steady)
    {
        std::vector<Motion> result;
        std::optional<mux::runtime::DynamicTimelineTrace> trace;
        auto resolve = [&](hstring const& name, Xaml::DependencyObject const& direct = nullptr)
        {
            if (!trace) trace.emplace();
            if (direct) return direct.as<Element>();
            if (name.empty()) return inherited.try_as<Element>();
            auto root = scope ? scope : inherited.try_as<Xaml::FrameworkElement>();
            auto element = root ? root.FindName(name).try_as<Element>() : nullptr;
            if (!element) throw hresult_invalid_argument(name);
            return element;
        };
        auto fade = [&](Element const& target, bool entering)
        {
            if (!target) return;
            result.push_back({ target, Element::OpacityProperty(), [entering](double t, Motion::Value const& base)
            {
                return box_value(unbox_value<double>(base) * (entering ? t : 1 - t));
            } });
        };
        auto move = [&](Element const& target, double x, double y, double from, double to, bool reverse = false, bool hint = false)
        {
            if (!target) return;
            auto size = target.ActualSize();
            result.push_back({ target, Element::RenderTransformProperty(), [=](double t, Motion::Value const& base) -> Motion::Value
            {
                using Matrix = mux::runtime::Affine;
                auto source = base.try_as<Xaml::Media::Transform>();
                Matrix matrix = source ? get_self<Transform>(source)->matrix() : Matrix::Identity();
                double progress = 1 - (1 - t) * (1 - t) * (1 - t);
                double factor = hint ? std::sin(t * 3.141592653589793) : reverse ? progress : 1 - progress;
                float scale = float(from + (to - from) * progress);
                matrix = matrix * Matrix::Scale(scale, scale, { size.x * .5f, size.y * .5f });
                matrix = matrix * Matrix::Translation(float(factor * x), float(factor * y));
                return Transform::project(matrix);
            } });
        };
        auto drill = [&](auto const& value, bool inward)
        {
            auto incoming = resolve(value.EntranceTargetName(), value.EntranceTarget());
            auto outgoing = resolve(value.ExitTargetName(), value.ExitTarget());
            fade(incoming, true);
            fade(outgoing, false);
            move(incoming, 0, 0, inward ? .9 : 1.1, 1);
            move(outgoing, 0, 0, 1, inward ? 1.1 : .9);
        };
        auto split = [&](auto const& value, bool opening)
        {
            auto opened = resolve(value.OpenedTargetName(), value.OpenedTarget());
            auto closed = resolve(value.ClosedTargetName(), value.ClosedTarget());
            auto content = resolve(value.ContentTargetName(), value.ContentTarget());
            auto [x, y] = displacement(value.ContentTranslationDirection(), value.ContentTranslationOffset());
            auto length = value.OpenedLength();
            auto ratio = length > 0 ? std::clamp(value.ClosedLength() / length, 0., 1.) : 1.;
            fade(opened, opening);
            fade(closed, !opening);
            move(opened, value.OffsetFromCenter(), 0, opening ? ratio : 1, opening ? 1 : ratio, !opening);
            move(content, x, y, 1, 1, !opening);
        };

        if (auto a = item.try_as<Animation::FadeInThemeAnimation>()) fade(resolve(a.TargetName()), true);
        else if (auto a = item.try_as<Animation::FadeOutThemeAnimation>()) fade(resolve(a.TargetName()), false);
        else if (auto a = item.try_as<Animation::PointerDownThemeAnimation>()) move(resolve(a.TargetName()), 0, 0, 1, .97);
        else if (auto a = item.try_as<Animation::PointerUpThemeAnimation>()) move(resolve(a.TargetName()), 0, 0, .97, 1);
        else if (auto a = item.try_as<Animation::DragItemThemeAnimation>()) move(resolve(a.TargetName()), 0, 0, 1, 1.05);
        else if (auto a = item.try_as<Animation::DropTargetItemThemeAnimation>()) move(resolve(a.TargetName()), 0, 0, 1.05, 1);
        else if (auto a = item.try_as<Animation::DragOverThemeAnimation>())
        {
            auto [x, y] = displacement(a.Direction(), a.ToOffset());
            move(resolve(a.TargetName()), x, y, 1, 1, true);
        }
        else if (auto a = item.try_as<Animation::DrillInThemeAnimation>()) drill(a, true);
        else if (auto a = item.try_as<Animation::DrillOutThemeAnimation>()) drill(a, false);
        else if (auto a = item.try_as<Animation::SplitOpenThemeAnimation>()) split(a, true);
        else if (auto a = item.try_as<Animation::SplitCloseThemeAnimation>()) split(a, false);
        else if (auto a = item.try_as<Animation::PopInThemeAnimation>())
        {
            auto target = resolve(a.TargetName());
            fade(target, true);
            move(target, a.FromHorizontalOffset(), a.FromVerticalOffset(), 1, 1);
        }
        else if (auto a = item.try_as<Animation::PopOutThemeAnimation>()) fade(resolve(a.TargetName()), false);
        else if (auto a = item.try_as<Animation::RepositionThemeAnimation>())
            move(resolve(a.TargetName()), a.FromHorizontalOffset(), a.FromVerticalOffset(), 1, 1);
        else if (auto a = item.try_as<Animation::SwipeBackThemeAnimation>())
            move(resolve(a.TargetName()), a.FromHorizontalOffset(), a.FromVerticalOffset(), 1, 1);
        else if (auto a = item.try_as<Animation::SwipeHintThemeAnimation>())
        {
            if (steady) trace.emplace();
            else move(resolve(a.TargetName()), a.ToHorizontalOffset(), a.ToVerticalOffset(), 1, 1, false, true);
        }
        else return std::nullopt;
        return result;
    }
}
