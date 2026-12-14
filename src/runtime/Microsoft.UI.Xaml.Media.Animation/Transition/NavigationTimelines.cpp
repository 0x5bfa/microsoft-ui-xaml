// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Frame/Frame.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "ThemeTimelines.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation::transitions
{
    namespace
    {
        using Mode = Animation::EasingMode;
        using Info = Animation::NavigationTransitionInfo;
        using Common = Animation::CommonNavigationTransitionInfo;
        using Entrance = Animation::EntranceNavigationTransitionInfo;
        using Continuum = Animation::ContinuumNavigationTransitionInfo;
        using Slide = Animation::SlideNavigationTransitionInfo;
        using Effect = Animation::SlideNavigationTransitionEffect;
        using Nav = Animation::NavigationTrigger;
        using Node = Xaml::implementation::UIElement;
        constexpr Curve incoming{ { .1f, .9f }, { .2f, 1 } };
        constexpr Curve outgoing{ { .7f, 0 }, { 1, .5f } };
        constexpr auto rotateX = L"Projection.RotationX";
        constexpr auto rotateY = L"Projection.RotationY";
        constexpr auto axisX = L"Projection.CenterOfRotationX";
        constexpr auto axisY = L"Projection.CenterOfRotationY";
        constexpr auto axisZ = L"Projection.CenterOfRotationZ";

        Animation::ExponentialEase exponential(double exponent, Mode mode = Mode::EaseOut)
        {
            Animation::ExponentialEase result;
            result.Exponent(exponent);
            result.EasingMode(mode);
            return result;
        }

        template<class Predicate>
        bool walk(Element const& root, Predicate const& visit)
        {
            for (auto const& child : Node::node(root).children())
                if (visit(child) || walk(child, visit)) return true;
            return false;
        }

        template<class Predicate>
        Element find(Element const& root, Predicate const& match)
        {
            Element result{ nullptr };
            walk(root, [&](Element const& child)
            {
                if (!match(child)) return false;
                result = child;
                return true;
            });
            return result;
        }

        void entrance(Tracks& tracks, bool enter, bool back)
        {
            if (enter && !back)
            {
                tracks.key(opacity, 0, 0);
                tracks.key(opacity, 1, 150);
                tracks.segment(y, 140, 0, 150, 300, incoming);
            }
            else if (enter) tracks.segment(opacity, 0, 1, 150, 300, incoming);
            else if (back)
            {
                tracks.key(opacity, 1, 0);
                tracks.key(opacity, 0, 150);
                tracks.segment(y, 0, 140, 0, 150, outgoing);
            }
            else tracks.segment(opacity, 1, 0, 0, 150, outgoing);
        }

        void slide(Tracks& tracks, Effect effect, bool enter, bool back)
        {
            if (effect == Effect::FromLeft || effect == Effect::FromRight)
            {
                double direction = effect == Effect::FromLeft ? 1 : -1;
                auto offset = (back != enter ? -200. : 150.) * direction;
                tracks.key(opacity, enter ? 0 : 1, 0);
                tracks.key(opacity, enter ? 1 : 0, 150);
                if (enter) tracks.segment(x, offset, 0, 150, 300, incoming);
                else tracks.segment(x, 0, offset, 0, 150, outgoing);
                return;
            }
            tracks.key(opacity, enter ? 0 : 1, 0);
            tracks.key(opacity, enter ? 0 : 1, 240);
            tracks.key(opacity, enter ? 1 : 0, 250);
            if (enter && !back)
            {
                tracks.key(y, 200, 0);
                tracks.key(y, 200, 250);
                tracks.ease(y, 0, 600, exponential(6));
            }
            else if (!enter && back)
            {
                tracks.key(y, 0, 0);
                tracks.ease(y, 200, 600, exponential(6, Mode::EaseIn));
            }
        }

        void drill(Tracks& tracks, bool enter, bool back)
        {
            double scale = enter ? (back ? 1.06 : .94) : (back ? .96 : 1.04);
            auto curve = enter && back ? Curve{ { .12f, 0 }, { 0, 1 } } : incoming;
            auto duration = enter ? (back ? 333 : 783) : 100;
            tracks.key(cx, tracks.bounds.Width * .5, 0);
            tracks.key(cy, tracks.bounds.Height * .5, 0);
            for (auto path : { sx, sy })
                tracks.segment(path, enter ? scale : 1, enter ? 1 : scale, 0, duration, curve);
            tracks.segment(opacity, enter ? 0 : 1, enter ? 1 : 0, 0, enter ? 333 : 100, { { .17f, .17f }, { 0, 1 } });
        }

        void turnstile(Tracks& tracks, bool enter, bool back, bool feathered, int64_t delay)
        {
            int64_t mid = (feathered ? 64 : 128) + delay;
            int64_t end = (feathered ? 278 : 556) + delay;
            double angle = enter != back ? -80 : 50;
            tracks.key(axisX, -.1, 0);
            tracks.key(axisZ, -100, 0);
            tracks.key(rotateY, enter ? angle : 0, 0);
            tracks.key(rotateY, enter ? angle : 0, enter ? mid : delay);
            tracks.ease(rotateY, enter ? 0 : angle, enter ? end : mid, exponential(6, enter ? Mode::EaseOut : Mode::EaseIn));
            tracks.key(opacity, enter ? 0 : 1, 0);
            tracks.key(opacity, enter ? 0 : 1, mid);
            tracks.key(opacity, enter ? 1 : 0, mid + 1);
        }

        void common(Common const& info, Element const& root, Tracks& page, bool enter, bool back, Boards const& boards)
        {
            std::vector<Element> marked;
            if (info.IsStaggeringEnabled())
                walk(root, [&](Element const& child)
                {
                    if (Common::GetIsStaggerElement(child) && child.Visibility() == Xaml::Visibility::Visible)
                    {
                        auto rect = child.TransformToVisual(root).TransformBounds({ 0, 0, child.RenderSize().Width, child.RenderSize().Height });
                        if (rect.X < page.bounds.Width && rect.Y < page.bounds.Height &&
                            rect.X + rect.Width > 0 && rect.Y + rect.Height > 0) marked.push_back(child);
                    }
                    return false;
                });
            if (marked.empty()) return turnstile(page, enter, back, false, 0);
            page.key(opacity, enter ? 0 : 1, 0);
            page.key(opacity, enter ? 1 : 0, 129);
            int64_t delay{};
            for (auto const& child : marked)
            {
                Tracks tracks(child, Node::node(child).bounds);
                turnstile(tracks, enter, back, true, delay);
                tracks.append(boards);
                delay += 33;
            }
        }

        void continuum(Continuum const& info, Element const& root, Tracks& page, bool enter, bool back, Boards const& boards)
        {
            Animation::CircleEase circle;
            circle.EasingMode(Mode::EaseOut);
            Element target{ nullptr };
            if (enter && !back)
            {
                page.key(cx, page.bounds.Width * .5, 0);
                page.key(cy, page.bounds.Height * .5, 0);
                for (auto path : { sx, sy })
                {
                    page.key(path, .9, 267);
                    page.ease(path, 1, 617, circle);
                }
                page.key(opacity, 0, 0);
                page.key(opacity, 1, 267);
                target = find(root, [](Element const& item) { return Continuum::GetIsEntranceElement(item); });
            }
            else if (!back)
            {
                page.key(opacity, 1, 0);
                page.key(opacity, 1, 120);
                page.ease(opacity, 0, 250, circle);
                target = info.ExitElement();
            }
            else if (enter)
            {
                page.key(opacity, 0, 0);
                page.key(opacity, 0, 267);
                page.ease(opacity, 1, 617, circle);
                target = info.ExitElement();
            }
            else
            {
                page.key(y, 0, 0);
                page.ease(y, 200, 250, exponential(6, Mode::EaseIn));
                page.key(opacity, 1, 0);
                page.key(opacity, 1, 240);
                page.key(opacity, 0, 250);
                return;
            }
            if (!target && (back || !enter))
                target = find(root, [](Element const& item) { return Continuum::GetIsExitElement(item); });
            if (!target || target == root) return;

            Tracks child(target, Node::node(target).bounds);
            child.key(axisX, 0, 0);
            child.key(axisY, back ? 0 : 1, 0);
            child.key(axisZ, 0, 0);
            child.key(cy, back ? 0 : child.bounds.Height, 0);
            if (enter && !back)
            {
                Animation::PowerEase power;
                power.Power(2);
                power.EasingMode(Mode::EaseOut);
                child.key(rotateX, -50, 267);
                child.ease(rotateX, 0, 617, power);
                child.key(y, 200, 267);
                child.ease(y, -40, 367, exponential(8));
                child.ease(y, 0, 617, exponential(.75, Mode::EaseInOut));
                for (auto path : { sx, sy })
                {
                    child.key(path, 1.5, 267);
                    child.ease(path, 1, 617, power);
                }
                child.key(opacity, 0, 0);
                child.key(opacity, 0, 267);
                child.ease(opacity, 1, 434, exponential(6));
            }
            else if (enter)
            {
                child.key(rotateX, -90, 267);
                child.ease(rotateX, 0, 467, exponential(4));
                child.key(y, -20, 267);
                child.ease(y, 0, 467, exponential(4));
                child.key(opacity, 0, 0);
                child.key(opacity, 1, 267);
            }
            else
            {
                child.key(rotateX, 0, 0);
                child.ease(rotateX, 80, 120, exponential(2, Mode::EaseIn));
                child.key(y, 0, 0);
                child.ease(y, 200, 120, exponential(6, Mode::EaseIn));
                for (auto path : { sx, sy })
                {
                    child.key(path, 1, 0);
                    child.ease(path, 1.5, 120, exponential(6, Mode::EaseIn));
                }
                child.key(opacity, 1, 0);
                child.key(opacity, 1, 100);
                child.key(opacity, 0, 120);
            }
            child.append(boards);
        }

        Animation::NavigationThemeTransition navigation_effect(Animation::TransitionCollection const& effects)
        {
            if (effects)
                for (auto const& effect : effects)
                    if (auto navigation = effect.try_as<Animation::NavigationThemeTransition>()) return navigation;
            return nullptr;
        }
    }

    void navigate(Animation::NavigationThemeTransition const& effect, Element const& element,
        Rect const& area, Trigger trigger, Boards const& boards)
    {
        auto page = element.try_as<Controls::Page>();
        if (!page || !page.Frame()) return;
        auto owner = page.Frame();
        auto frame = get_self<Controls::implementation::Frame>(owner);
        bool enter = trigger == Trigger::Load;
        bool back = frame->navigation_mode() == Navigation::NavigationMode::Back;
        auto info = frame->navigation_transition();
        if (!info)
        {
            // An explicit page transition wins over the Frame's defaults.
            Animation::NavigationThemeTransition selected{ nullptr };
            if (auto current = owner.Content().try_as<Controls::Page>())
                selected = navigation_effect(current.Transitions());
            if (!selected) selected = navigation_effect(owner.ContentTransitions());
            if (!selected && frame->initial_page() && !back) return;
            info = (selected ? selected : effect).DefaultNavigationTransitionInfo();
            if (info) frame->set_navigation_transition(info);
            else info = Entrance();
        }
        if (auto custom = info.try_as<Animation::INavigationTransitionInfoPrivate>())
        {
            auto reason = back ? (enter ? Nav::BackNavigatingTo : Nav::BackNavigatingAway) :
                (enter ? Nav::NavigatingTo : Nav::NavigatingAway);
            custom.CreateStoryboards(element, reason, boards);
            return;
        }
        if (info.try_as<Animation::SuppressNavigationTransitionInfo>()) return;
        if (info.try_as<Entrance>())
        {
            auto marked = find(element, [](Element const& item) { return Entrance::GetIsTargetElement(item); });
            Tracks tracks(marked ? marked : element, marked ? Node::node(marked).bounds : area);
            entrance(tracks, enter, back);
            tracks.append(boards);
            return;
        }

        Tracks tracks(element, area);
        if (auto value = info.try_as<Slide>()) slide(tracks, value.Effect(), enter, back);
        else if (info.try_as<Animation::DrillInNavigationTransitionInfo>()) drill(tracks, enter, back);
        else if (auto value = info.try_as<Common>()) common(value, element, tracks, enter, back, boards);
        else if (auto value = info.try_as<Continuum>()) continuum(value, element, tracks, enter, back, boards);
        else entrance(tracks, enter, back);
        tracks.append(boards);
    }
}
