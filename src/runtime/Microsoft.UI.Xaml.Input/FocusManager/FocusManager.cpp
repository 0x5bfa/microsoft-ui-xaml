// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/PopupHost/PopupHost.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManager/FocusNavigation.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusedElementRemovedEventArgs/FocusedElementRemovedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusMovementResult/FocusMovementResult.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/NoFocusCandidateFoundEventArgs/NoFocusCandidateFoundEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManagerGotFocusEventArgs/FocusManagerGotFocusEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/FocusManagerLostFocusEventArgs/FocusManagerLostFocusEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/GettingFocusEventArgs/GettingFocusEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/LosingFocusEventArgs/LosingFocusEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/Bubbling.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBlock/TextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/RichTextBlock.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/Hyperlink/Hyperlink.mux.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    using Manager = Hosting::implementation::WindowsXamlManager;
    using Island = Hosting::implementation::DesktopWindowXamlSource;
    using Node = Xaml::implementation::UIElement;
    using Target = Xaml::DependencyObject;
    using Element = Xaml::UIElement;
    using Direction = Input::FocusNavigationDirection;
    using Device = Input::FocusInputDeviceKind;
    using Rect = mux::runtime::Rect;

    static Target logical_target(Element const& item)
    {
        if (auto text = item.try_as<Controls::TextBlock>())
            if (auto link = get_self<Controls::implementation::TextBlock>(text)->focusedLink.get()) return link;
        return item;
    }

    Element FocusManager::focus_visual(Target const& target)
    {
        if (auto link = target.try_as<Documents::Hyperlink>())
        {
            auto owner = get_self<Documents::implementation::Hyperlink>(link)->host();
            if (auto rich = owner.try_as<Controls::RichTextBlock>())
                return get_self<Controls::implementation::RichTextBlock>(rich)->presenter();
            return owner.try_as<Controls::TextBlock>();
        }
        return target.try_as<Element>();
    }

    struct FocusEvents
    {
        event<FocusManager::Handler<Input::FocusManagerGotFocusEventArgs>> GotFocus;
        event<FocusManager::Handler<Input::FocusManagerLostFocusEventArgs>> LostFocus;
        event<FocusManager::Handler<Input::GettingFocusEventArgs>> GettingFocus;
        event<FocusManager::Handler<Input::LosingFocusEventArgs>> LosingFocus;
        event<Input::FocusedElementRemovedEventHandler> FocusedElementRemoved;
        struct Subscription
        {
            weak_ref<Xaml::XamlRoot> root;
            weak_ref<Element> item;
            int64_t visibility;
            int64_t enabled;
        };
        std::vector<Subscription> subscriptions;
        weak_ref<Xaml::XamlRoot> lastRoot;
    };

    static std::shared_ptr<FocusEvents> events()
    {
        auto& source = Manager::current().focusEvents;
        if (!source) source = std::make_shared<FocusEvents>();
        return source;
    }

    event_token FocusManager::GotFocus(Handler<Input::FocusManagerGotFocusEventArgs> const& handler)
    {
        return events()->GotFocus.add(handler);
    }

    void FocusManager::GotFocus(event_token const& token) noexcept
    {
        if (Manager::GetForCurrentThread()) events()->GotFocus.remove(token);
    }

    event_token FocusManager::LostFocus(Handler<Input::FocusManagerLostFocusEventArgs> const& handler)
    {
        return events()->LostFocus.add(handler);
    }

    void FocusManager::LostFocus(event_token const& token) noexcept
    {
        if (Manager::GetForCurrentThread()) events()->LostFocus.remove(token);
    }

    event_token FocusManager::GettingFocus(Handler<Input::GettingFocusEventArgs> const& handler)
    {
        return events()->GettingFocus.add(handler);
    }

    void FocusManager::GettingFocus(event_token const& token) noexcept
    {
        if (Manager::GetForCurrentThread()) events()->GettingFocus.remove(token);
    }

    event_token FocusManager::LosingFocus(Handler<Input::LosingFocusEventArgs> const& handler)
    {
        return events()->LosingFocus.add(handler);
    }

    void FocusManager::LosingFocus(event_token const& token) noexcept
    {
        if (Manager::GetForCurrentThread()) events()->LosingFocus.remove(token);
    }

    event_token FocusManager::FocusedElementRemoved(Input::FocusedElementRemovedEventHandler const& handler)
    {
        return events()->FocusedElementRemoved.add(handler);
    }

    void FocusManager::FocusedElementRemoved(event_token const& token) noexcept
    {
        if (Manager::GetForCurrentThread()) events()->FocusedElementRemoved.remove(token);
    }

    Target FocusManager::removed(Element const& old, Element const& proposed)
    {
        if (!Manager::GetForCurrentThread()) return proposed;
        auto source = events();
        if (!source->FocusedElementRemoved) return proposed;
        auto args = make_self<FocusedElementRemovedEventArgs>(logical_target(old), proposed);
        source->FocusedElementRemoved(nullptr, args.as<Input::FocusedElementRemovedEventArgs>());
        return args->NewFocusedElement();
    }

    // Visibility changes do not detach a visual. Observe the path for each
    // island's logical focus, including ancestors that can hide the target.
    static void observe_focus(FocusEvents& source, Xaml::XamlRoot const& root, Element target)
    {
        auto property = Element::VisibilityProperty();
        std::erase_if(source.subscriptions, [&](auto const& entry)
        {
            auto owner = entry.root.get();
            if (owner && owner != root) return false;
            if (auto item = entry.item.get())
            {
                item.UnregisterPropertyChangedCallback(property, entry.visibility);
                if (entry.enabled) item.UnregisterPropertyChangedCallback(Controls::Control::IsEnabledProperty(), entry.enabled);
            }
            return true;
        });
        for (; target; target = Node::node(target).visual_parent())
        {
            auto token = target.RegisterPropertyChangedCallback(property, [](Target const& sender, auto const&)
            {
                auto item = sender.as<Element>();
                if (item.Visibility() == Xaml::Visibility::Visible) return;
                if (auto host = Node::node(item).host()) mux::runtime::focus_removed(*host, item);
            });
            int64_t enabled{};
            if (auto control = target.try_as<Controls::Control>())
            {
                enabled = control.RegisterPropertyChangedCallback(Controls::Control::IsEnabledProperty(),
                    [](Target const& sender, auto const&)
                    {
                        auto item = sender.as<Controls::Control>();
                        if (item.IsEnabled() || item.AllowFocusWhenDisabled()) return;
                        if (auto host = Node::node(item).host()) mux::runtime::focus_removed(*host, item);
                    });
            }
            source.subscriptions.push_back({ make_weak(root), make_weak(target), token, enabled });
        }
    }

    Xaml::XamlRoot FocusManager::active_root()
    {
        if (!Manager::GetForCurrentThread()) return nullptr;
        auto last = events()->lastRoot.get();
        if (last)
        {
            auto host = get_self<Xaml::implementation::XamlRoot>(last)->host;
            if (!host || host->closing) last = nullptr;
        }
        for (auto& weak : Manager::current().roots)
            if (auto island = weak.get())
            {
                auto surface = get_self<Island>(island)->host;
                if (!surface || surface->closing) continue;
                if (island.HasFocus()) return surface->root;
                if (!last) last = surface->root;
            }
        return last;
    }

    mux::runtime::Object FocusManager::GetFocusedElement()
    {
        auto root = active_root();
        return root ? GetFocusedElement(root) : nullptr;
    }

    mux::runtime::Object FocusManager::GetFocusedElement(Xaml::XamlRoot const& root)
    {
        if (!root) throw hresult_invalid_argument();
        auto host = get_self<Xaml::implementation::XamlRoot>(root)->host;
        return host ? logical_target(host->focused.get()) : nullptr;
    }

    static mux::runtime::Visuals stops(Element const& scope, Element const& current)
    {
        mux::runtime::Visuals items;
        std::set<Element> visited;
        mux::runtime::tab_stops(scope, current, items, visited);
        return items;
    }

    Target FocusManager::FindFirstFocusableElement(Target const& scope)
    {
        if (!scope) throw hresult_invalid_argument();
        auto list = stops(scope.try_as<Element>(), nullptr);
        return list.empty() ? nullptr : list.front();
    }

    Target FocusManager::FindLastFocusableElement(Target const& scope)
    {
        if (!scope) throw hresult_invalid_argument();
        auto list = stops(scope.try_as<Element>(), nullptr);
        return list.empty() ? nullptr : list.back();
    }

    static Rect bounds(Element const& item)
    {
        auto size = item.RenderSize();
        return item.TransformToVisual(nullptr).TransformBounds({ 0, 0, size.Width, size.Height });
    }

    static Direction local_direction(Element const& item, Direction direction)
    {
        if (auto fe = item.try_as<Xaml::FrameworkElement>(); fe && fe.FlowDirection() == Xaml::FlowDirection::RightToLeft)
        {
            if (direction == Direction::Left) return Direction::Right;
            if (direction == Direction::Right) return Direction::Left;
        }
        return direction;
    }

    static Target directional_link(Element const& item, Direction direction)
    {
        switch (local_direction(item, direction))
        {
        case Direction::Left: return item.XYFocusLeft();
        case Direction::Right: return item.XYFocusRight();
        case Direction::Up: return item.XYFocusUp();
        case Direction::Down: return item.XYFocusDown();
        default: throw hresult_invalid_argument();
        }
    }

    static XYFocusNavigationStrategyOverride resolve_strategy(Element current, Direction direction,
        XYFocusNavigationStrategyOverride requested)
    {
        using Override = XYFocusNavigationStrategyOverride;
        if (requested != Override::Auto && requested != Override::None) return requested;
        // Auto on the options explicitly skips the current element's local preference.
        if (requested == Override::Auto && current) current = Node::node(current).visual_parent();
        for (; current; current = Node::node(current).visual_parent())
        {
            XYFocusNavigationStrategy strategy{};
            switch (local_direction(current, direction))
            {
            case Direction::Left: strategy = current.XYFocusLeftNavigationStrategy(); break;
            case Direction::Right: strategy = current.XYFocusRightNavigationStrategy(); break;
            case Direction::Up: strategy = current.XYFocusUpNavigationStrategy(); break;
            case Direction::Down: strategy = current.XYFocusDownNavigationStrategy(); break;
            default: throw hresult_invalid_argument();
            }
            switch (strategy)
            {
            case XYFocusNavigationStrategy::Projection: return Override::Projection;
            case XYFocusNavigationStrategy::NavigationDirectionDistance: return Override::NavigationDirectionDistance;
            case XYFocusNavigationStrategy::RectilinearDistance: return Override::RectilinearDistance;
            default: break;
            }
        }
        return Override::Projection;
    }

    Target FocusManager::FindNextElement(Direction direction)
    {
        return FindNextElement(direction, nullptr);
    }

    Target FocusManager::FindNextElement(Direction direction, Options const& options)
    {
        return search(direction, options, true, false);
    }

    Target FocusManager::search_from(Direction direction, mux::runtime::Object const& root, Rect hint, Rect exclusion,
        bool ignoreClipping, bool ignoreCone)
    {
        auto scope = root.try_as<Element>();
        if (!scope) throw hresult_invalid_argument();
        Options options;
        options.SearchRoot(scope);
        options.HintRect(hint);
        options.ExclusionRect(exclusion);
        return search(direction, options, ignoreClipping, ignoreCone);
    }

    static Rect visible_bounds(Element const& item, bool ignoreClipping)
    {
        auto rect = bounds(item);
        if (!ignoreClipping)
            for (auto parent = item; parent; parent = Node::node(parent).visual_parent())
            {
                auto clip = Node::node(parent).local_clip();
                if (!clip) continue;
                auto area = parent.TransformToVisual(nullptr).TransformBounds(*clip);
                auto x = std::max(rect.X, area.X), y = std::max(rect.Y, area.Y);
                auto right = std::min(rect.X + rect.Width, area.X + area.Width);
                auto bottom = std::min(rect.Y + rect.Height, area.Y + area.Height);
                if (x >= right || y >= bottom) return {};
                rect = { x, y, right - x, bottom - y };
            }
        return rect;
    }

    Target FocusManager::search(Direction direction, Options const& options, bool ignoreClipping, bool ignoreCone)
    {
        if (direction == Direction::None) throw hresult_invalid_argument();
        Element scope = options ? options.SearchRoot().try_as<Element>() : nullptr;
        auto root = scope ? scope.XamlRoot() : active_root();
        auto host = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
        Element current = host ? host->focused.get() : nullptr;
        if (!scope && host)
        {
            scope = host->overlays.empty() ? mux::runtime::popups::scope(*host) : host->overlays.back().presenter.as<Element>();
            if (!scope) scope = mux::runtime::engaged_control(current);
            if (!scope) scope = root.Content();
        }
        if (!scope) return nullptr;
        auto list = stops(scope, current);
        auto excluded = options ? options.ExclusionRect() : Rect{};
        if (excluded.Width > 0 && excluded.Height > 0)
            std::erase_if(list, [&](auto const& candidate)
            {
                auto rect = bounds(candidate);
                return rect.X < excluded.X + excluded.Width && rect.X + rect.Width > excluded.X &&
                    rect.Y < excluded.Y + excluded.Height && rect.Y + rect.Height > excluded.Y;
            });
        if (direction == Direction::Next || direction == Direction::Previous)
        {
            if (direction == Direction::Previous) std::reverse(list.begin(), list.end());
            auto it = std::find(list.begin(), list.end(), current);
            if (it == list.end()) it = list.begin();
            else if (++it == list.end() && scope.TabFocusNavigation() == KeyboardNavigationMode::Cycle) it = list.begin();
            return it == list.end() ? nullptr : *it;
        }

        Element overrideRoot{ nullptr };
        Target link{ nullptr };
        for (auto item = current; item; item = Node::node(item).visual_parent())
        {
            auto candidate = directional_link(item, direction);
            if (candidate && std::find(list.begin(), list.end(), candidate.try_as<Element>()) != list.end())
            {
                if (item == current) return candidate;
                link = candidate;
                overrideRoot = item;
                break;
            }
            if (item == scope) break;
        }

        auto hint = options ? options.HintRect() : Rect{};
        if (hint.Width <= 0 || hint.Height <= 0)
        {
            if (!current) return list.empty() ? nullptr : list.front();
            hint = bounds(current);
        }
        auto strategy = resolve_strategy(current, direction, options ?
            options.XYFocusNavigationStrategyOverride() : XYFocusNavigationStrategyOverride::None);
        bool horizontal = direction == Direction::Left || direction == Direction::Right;
        bool reverse = direction == Direction::Left || direction == Direction::Up;
        auto axis = [horizontal](Rect value)
        {
            if (!horizontal) return Rect{ value.Y, value.X, value.Height, value.Width };
            return value;
        };
        auto origin = axis(hint);
        std::pair<float, float> best{ INFINITY, INFINITY };
        Element result{ nullptr };
        for (auto const& item : list)
        {
            if (item == current) continue;
            auto rect = axis(visible_bounds(item, ignoreClipping));
            if (rect.Width <= 0 || rect.Height <= 0) continue;
            float along = rect.X - origin.X + (rect.Width - origin.Width) * .5f;
            if (reverse) along = -along;
            if (along <= 0) continue;
            auto across = std::abs(rect.Y - origin.Y + (rect.Height - origin.Height) * .5f);
            auto gap = std::max(0.f, across - (origin.Height + rect.Height) * .5f);
            auto distance = std::max(0.f, along - (rect.Width + origin.Width) * .5f);
            if (horizontal && !ignoreCone && gap > along &&
                strategy != XYFocusNavigationStrategyOverride::NavigationDirectionDistance &&
                strategy != XYFocusNavigationStrategyOverride::RectilinearDistance) continue;
            std::pair<float, float> score;
            if (strategy == XYFocusNavigationStrategyOverride::NavigationDirectionDistance)
                score = { distance, across };
            else if (strategy == XYFocusNavigationStrategyOverride::RectilinearDistance)
                score = { distance + gap, across };
            else score = { gap == 0 ? 0.f : 1.f, distance + gap * 2 + across * .1f };
            if (score >= best) continue;
            result = item;
            best = score;
        }
        if (result && overrideRoot)
        {
            for (auto parent = result; parent; parent = Node::node(parent).visual_parent())
                if (parent == overrideRoot) return result;
            return link;
        }
        return result;
    }

    void FocusManager::engage(mux::runtime::Object const& value)
    {
        auto item = value.try_as<Controls::Control>();
        if (!item) throw hresult_invalid_argument();
        auto host = Node::node(item).host();
        if (!host || mux::runtime::engaged_control(host->focused.get())) throw hresult_illegal_method_call();
        item.IsFocusEngaged(true);
    }

    bool FocusManager::set_focused(Target const& target, Xaml::FocusState state, bool animate, bool force,
        Direction direction, bool requestActivation)
    {
        if (!target) throw hresult_invalid_argument();
        auto element = focus_visual(target);
        if (!element || state == Xaml::FocusState::Unfocused) return false;
        auto host = Node::node(element).host();
        if (!host || !mux::runtime::focus_target(*host, element, state, direction, requestActivation)) return false;
        if (host->focused.get() != element) return true;
        if (auto link = target.try_as<Documents::Hyperlink>())
            get_self<Controls::implementation::TextBlock>(element.as<Controls::TextBlock>())->focus_link(link, state);
        if (force || state == Xaml::FocusState::Keyboard)
        {
            Xaml::BringIntoViewOptions options;
            options.AnimationDesired(animate);
            element.StartBringIntoView(options);
        }
        return true;
    }

    Element FocusManager::FindNextFocusableElement(Direction direction)
    {
        return FindNextElement(direction).try_as<Element>();
    }

    Element FocusManager::FindNextFocusableElement(Direction direction, Rect const& hint)
    {
        Options options;
        options.HintRect(hint);
        return FindNextElement(direction, options).try_as<Element>();
    }

    bool FocusManager::TryMoveFocus(Direction direction) { return TryMoveFocus(direction, nullptr); }

    bool FocusManager::TryMoveFocus(Direction direction, Options const& options)
    {
        auto item = FindNextElement(direction, options).try_as<Element>();
        if (!item)
        {
            auto scope = options ? options.SearchRoot().try_as<Element>() : nullptr;
            auto root = scope ? scope.XamlRoot() : active_root();
            auto host = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
            auto current = host ? host->focused.get() : nullptr;
            if (current) mux::runtime::focus_missing(current, direction);
            return false;
        }
        auto host = Node::node(item).host();
        return host && host->focus(item, Xaml::FocusState::Keyboard, direction);
    }

    FocusManager::Result FocusManager::TryFocusAsync(Target item, Xaml::FocusState state)
    {
        if (!item) throw hresult_invalid_argument();
        auto target = focus_visual(item);
        auto link = item.try_as<Documents::Hyperlink>();
        if (!target || !target.XamlRoot() || !(link ? link.IsTabStop() : target.IsTabStop()))
            co_return make<FocusMovementResult>(false);
        for (auto parent = target; parent; parent = Node::node(parent).visual_parent())
            if (parent.Visibility() != Xaml::Visibility::Visible || !Node::node(parent).enabled())
                co_return make<FocusMovementResult>(false);
        co_return make<FocusMovementResult>(set_focused(item, state, false, false, Direction::None, true));
    }

    FocusManager::Result FocusManager::TryMoveFocusAsync(Direction direction)
    {
        co_return make<FocusMovementResult>(TryMoveFocus(direction));
    }

    FocusManager::Result FocusManager::TryMoveFocusAsync(Direction direction, Options options)
    {
        co_return make<FocusMovementResult>(TryMoveFocus(direction, options));
    }
}

namespace mux::runtime
{
    namespace focus = xaml::Input::implementation;
    using FocusDirection = xaml::Input::FocusNavigationDirection;
    using Device = xaml::Input::FocusInputDeviceKind;
    using Node = xaml::implementation::UIElement;
    using State = xaml::FocusState;

    template<class Args, class Implementation>
    static void route_focus(Visual const& source, Implementation& data, std::wstring_view name)
    {
        data->original.set(source);
        auto args = data.template as<Args>();
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Visual, Args>;
        bubble(source, [&](Node& node) { node.raise<Handler>(name, node.self(), args); });
    }

    void focus_missing(Visual const& source, FocusDirection direction)
    {
        auto data = winrt::make_self<focus::NoFocusCandidateFoundEventArgs>();
        data->direction = direction;
        data->device = Device::Keyboard;
        route_focus<xaml::Input::NoFocusCandidateFoundEventArgs>(source, data, L"Microsoft.UI.Xaml.UIElement.NoFocusCandidateFound");
    }

    static bool route_request(Host& host, Visual const& before, Visual& target, State state, FocusDirection direction, winrt::guid correlation)
    {
        auto events = focus::Manager::GetForCurrentThread() ? focus::events() : nullptr;
        auto prepare = [&](auto& data)
        {
            data->previous.set(before);
            data->next.set(target);
            data->device = state == State::Keyboard ? Device::Keyboard : state == State::Pointer ? Device::Mouse : Device::None;
            data->state = state;
            data->direction = direction;
            data->canChange = !!target;
            data->correlation = correlation;
        };
        auto accept = [&](auto& data)
        {
            data->canChange = false;
            if (data->Cancel() || host.focused.get() != before) return false;
            if (!target) return true;
            target = data->next.get().template try_as<Visual>();
            return target && target.XamlRoot() == host.root && !host.closing && popups::allows_focus(host, target) &&
                Node::node(target).enabled() && target.Visibility() == xaml::Visibility::Visible;
        };
        if (before)
        {
            auto data = winrt::make_self<focus::LosingFocusEventArgs>();
            prepare(data);
            using Args = xaml::Input::LosingFocusEventArgs;
            route_focus<Args>(before, data, L"Microsoft.UI.Xaml.UIElement.LosingFocus");
            if (events) events->LosingFocus(nullptr, data.as<Args>());
            if (!accept(data)) return false;
        }
        std::set<Visual> visited;
        while (target && target != before)
        {
            if (!visited.insert(target).second) return false;
            auto proposed = target;
            auto data = winrt::make_self<focus::GettingFocusEventArgs>();
            prepare(data);
            using Args = xaml::Input::GettingFocusEventArgs;
            route_focus<Args>(target, data, L"Microsoft.UI.Xaml.UIElement.GettingFocus");
            if (events) events->GettingFocus(nullptr, data.as<Args>());
            if (!accept(data)) return false;
            if (target == proposed) break;
        }
        if (events && target != before)
        {
            if (target) events->lastRoot = host.root;
            focus::observe_focus(*events, host.root, target);
        }
        return target != before;
    }

    bool focus_request(Host& host, Visual const& before, Visual& target, State& state, FocusDirection direction, winrt::guid correlation)
    {
        if (!target && before && retarget_removal(host, before, target, state))
        {
            if (host.focused.get() != before || host.closing || target == before) return false;
            if (target && route_request(host, before, target, state, FocusDirection::Next, correlation)) return true;
            // A canceled or invalid replacement cannot leave focus on the detached visual.
            if (host.focused.get() != before || host.closing) return false;
            target = nullptr;
            state = State::Unfocused;
        }
        return route_request(host, before, target, state, direction, correlation);
    }

    void focus_changed(Visual const& source, bool gained, winrt::guid correlation)
    {
        if (!focus::Manager::GetForCurrentThread()) return;
        auto events = focus::events();
        if (gained)
        {
            events->lastRoot = source.XamlRoot();
            if (events->GotFocus) events->GotFocus(nullptr, winrt::make<focus::FocusManagerGotFocusEventArgs>(source, correlation));
        }
        else if (events->LostFocus)
            events->LostFocus(nullptr, winrt::make<focus::FocusManagerLostFocusEventArgs>(source, correlation));
    }
}
