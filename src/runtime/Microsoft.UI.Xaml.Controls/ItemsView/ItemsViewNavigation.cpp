// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsView/ItemsView.mux.h"
#include "runtime/Microsoft.UI.Private.Controls/ItemsViewTestHooks/ItemsViewTestHooks.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Hooks = UI::Private::Controls::implementation::ItemsViewTestHooks;
        using Order = Controls::IndexBasedLayoutOrientation;

        bool focusable_item(Xaml::UIElement const& element)
        {
            auto control = element.try_as<Controls::Control>();
            return control && (control.IsEnabled() || control.AllowFocusWhenDisabled()) &&
                control.IsTabStop() && control.Visibility() == Xaml::Visibility::Visible;
        }
    }

    ItemsView::Rect ItemsView::item_bounds(Visual const& element)
    {
        auto size = element.RenderSize();
        return element.TransformToVisual(repeater()).TransformBounds({ 0, 0, size.Width, size.Height });
    }

    bool ItemsView::TryGetItemIndex(double x, double y, int32_t& index)
    {
        index = nearest(x, y, false);
        return index >= 0;
    }

    int32_t ItemsView::nearest(double x, double y, bool focusable, bool railX, bool railY)
    {
        auto part = repeater();
        auto scroll = ScrollView();
        if (!part || !scroll) return -1;
        auto layout = Layout();
        auto order = layout ? layout.IndexBasedLayoutOrientation() : Order::None;
        double zoom = scroll.ZoomFactor();
        double targetX = railX ? navigationPoint.X * zoom :
            std::clamp(scroll.HorizontalOffset() + scroll.ViewportWidth() * x, 0., scroll.ExtentWidth() * zoom);
        double targetY = railY ? navigationPoint.Y * zoom :
            std::clamp(scroll.VerticalOffset() + scroll.ViewportHeight() * y, 0., scroll.ExtentHeight() * zoom);
        int32_t result = -1;
        std::pair<double, double> best{ INFINITY, INFINITY };
        for (auto const& child : node(part).children())
        {
            int32_t index = part.GetElementIndex(child);
            if (index < 0 || (focusable && !focusable_item(child))) continue;
            auto rect = item_bounds(child);
            auto dx = std::abs((rect.X + rect.Width * (railX ? .5 : x <= .5 ? 0. : 1.)) * zoom - targetX);
            auto dy = std::abs((rect.Y + rect.Height * (railY ? .5 : y <= .5 ? 0. : 1.)) * zoom - targetY);
            // Index-based layouts prefer a matching row or column. Free-form
            // layouts compare the squared distance to the requested corner.
            auto score = order == Order::TopToBottom ? std::pair{ dx, dy } :
                order == Order::LeftToRight ? std::pair{ dy, dx } : std::pair{ dx * dx + dy * dy, 0. };
            if (score < best)
            {
                best = score;
                result = index;
            }
        }
        return result;
    }

    void ItemsView::update_reference(bool force)
    {
        auto part = repeater();
        auto index = CurrentItemIndex();
        auto child = part && index >= 0 ? part.TryGetElement(index) : nullptr;
        if (!child) referenceIndex = -1;
        else if (force || referenceIndex < 0 || !part.TryGetElement(referenceIndex)) referenceIndex = index;
        Point next{ -1, -1 };
        if (referenceIndex >= 0)
        {
            auto rect = item_bounds(part.TryGetElement(referenceIndex));
            next = { rect.X + rect.Width / 2, rect.Y + rect.Height / 2 };
        }
        if (navigationPoint != next)
        {
            navigationPoint = next;
            Hooks::notify(self().as<Controls::ItemsView>());
        }
    }

    void ItemsView::getting_focus(Visual const& element, Input::GettingFocusEventArgs const& args)
    {
        if (args.FocusState() != Xaml::FocusState::Keyboard) return;
        auto part = repeater();
        if (!part) return;
        auto index = part.GetElementIndex(element);
        if (index < 0) return;
        auto old = args.OldFocusedElement().try_as<Visual>();
        while (old && old != part) old = node(old).visual_parent();
        bool entering = !old;
        auto target = CurrentItemIndex();
        if (entering && index != target)
        {
            auto direction = args.Direction();
            using Direction = Input::FocusNavigationDirection;
            if (target < 0 && (direction == Direction::Next || direction == Direction::Previous))
            {
                auto selected = model().SelectedIndex();
                if (selected && SelectionMode() == Mode::Single && TabNavigation() == Input::KeyboardNavigationMode::Once &&
                    focusable_item(model().SelectedItem().try_as<Visual>())) target = selected.GetAt(0);
                else
                {
                    auto edge = direction == Direction::Next ? 0. : 1.;
                    target = nearest(edge, edge, true);
                }
            }
            if (target >= 0 && target < count() && target != index)
            {
                if (!part.TryGetElement(target)) bring(target, nullptr, false);
                auto child = part.TryGetElement(target);
                if (focusable_item(child) && args.TrySetNewFocusedElement(child))
                {
                    current.get().Select(target);
                    update_reference(true);
                    return;
                }
            }
        }
        current.get().Select(index);
        update_reference(!navigating);
        if (!entering) interact(index, Trigger::EnterKey, true);
    }

    void ItemsView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !IsEnabled()) return;
        if (args.Key() == Key::A && (GetKeyState(VK_CONTROL) & 0x8000) &&
            (SelectionMode() == Mode::Multiple || SelectionMode() == Mode::Extended))
        {
            SelectAll();
            args.Handled(true);
        }
    }

    void ItemsView::navigate(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !enabled()) return;
        auto key = args.Key();
        switch (key)
        {
        case Key::Left: case Key::Right: case Key::Up: case Key::Down:
        case Key::PageUp: case Key::PageDown: case Key::Home: case Key::End: break;
        default: return;
        }
        auto opposite = [](Key a, Key b)
        {
            return (a == Key::Left && b == Key::Right) || (a == Key::Up && b == Key::Down) ||
                (a == Key::PageUp && b == Key::PageDown) || (a == Key::Home && b == Key::End);
        };
        if (!keys.empty() && (opposite(keys.back(), key) || opposite(key, keys.back())))
        {
            keys.pop_back();
            args.Handled(true);
            return;
        }
        if (key == Key::Home || key == Key::End) keys.clear();
        if (keys.size() < 4 || args.KeyStatus().RepeatCount <= 1) keys.push_back(key);
        args.Handled(scrolling || navigating || drain_keys());
    }

    bool ItemsView::drain_keys()
    {
        if (navigating) return false;
        navigating = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ navigating };
        bool moved = false;
        while (!keys.empty() && !scrolling)
        {
            auto key = keys.front();
            keys.pop_front();
            moved |= move_focus(key);
        }
        return moved;
    }

    int32_t ItemsView::neighbor(Key key, int32_t index)
    {
        auto part = repeater();
        if (!part || !count()) return -1;
        bool horizontal = key == Key::Left || key == Key::Right;
        bool previous = key == Key::Left || key == Key::Up || key == Key::Home || key == Key::PageUp;
        if (horizontal && FlowDirection() == Xaml::FlowDirection::RightToLeft) previous = !previous;
        auto layout = Layout();
        auto order = layout ? layout.IndexBasedLayoutOrientation() : Order::None;
        bool page = key == Key::PageUp || key == Key::PageDown;
        bool edge = key == Key::Home || key == Key::End;
        if (page)
        {
            auto scroll = ScrollView();
            if (!scroll) return -1;
            bool vertical = order == Order::LeftToRight || scroll.ScrollableHeight() > 0;
            double ratio = previous ? 0. : 1.;
            for (int pass = 0; pass < 2; ++pass)
            {
                auto next = vertical ? nearest(.5, ratio, true, true, false) : nearest(ratio, .5, true, false, true);
                if (next >= 0 && next != index) return next;
                ratio += previous ? -1 : 1;
            }
        }
        if (edge || page || index < 0 || (horizontal ? order == Order::LeftToRight : order == Order::TopToBottom))
        {
            int step = previous ? -1 : 1;
            int next = index + step;
            if (edge || index < 0)
            {
                next = previous ? 0 : count() - 1;
                step = previous ? 1 : -1;
            }
            for (; next >= 0 && next < count(); next += step)
            {
                auto child = part.GetOrCreateElement(next);
                if (focusable_item(child)) return next;
            }
            return -1;
        }

        auto from = part.TryGetElement(index);
        if (!from) return -1;
        auto here = item_bounds(from);
        double main = horizontal ? here.X + here.Width / 2. : here.Y + here.Height / 2.;
        double cross = horizontal ? navigationPoint.Y : navigationPoint.X;
        std::pair<double, double> best{ INFINITY, INFINITY };
        int32_t result = -1;
        for (auto const& child : node(part).children())
        {
            if (child == from || !focusable_item(child)) continue;
            auto rect = item_bounds(child);
            double dx = rect.X + rect.Width / 2., dy = rect.Y + rect.Height / 2.;
            double delta = ((horizontal ? dx : dy) - main) * (previous ? -1 : 1);
            if (delta <= 0) continue;
            double deviation = std::abs((horizontal ? dy : dx) - cross);
            auto score = order == Order::None ? std::pair{ delta * delta + deviation * deviation, 0. } :
                std::pair{ delta, deviation };
            if (score < best)
            {
                best = score;
                result = part.GetElementIndex(child);
            }
        }
        return result;
    }

    bool ItemsView::move_focus(Key key)
    {
        auto previous = CurrentItemIndex();
        auto index = neighbor(key, previous);
        if (index < 0 || index == previous) return false;
        auto part = repeater();
        if (!part || index >= count()) return false;
        Xaml::BringIntoViewOptions options;
        if (key == Key::Home || key == Key::End)
        {
            double ratio = key == Key::Home ? 0. : 1.;
            options.HorizontalAlignmentRatio(ratio);
            options.VerticalAlignmentRatio(ratio);
        }
        bring(index, options, false);
        auto child = part.TryGetElement(index);
        if (!child || !child.Focus(Xaml::FocusState::Keyboard)) return false;
        if (CurrentItemIndex() != index) current.get().Select(index);
        auto order = Layout() ? Layout().IndexBasedLayoutOrientation() : Order::None;
        bool reset = key == Key::Home || key == Key::End || order == Order::None ||
            (order == Order::LeftToRight && (key == Key::Left || key == Key::Right)) ||
            (order == Order::TopToBottom && (key == Key::Up || key == Key::Down));
        update_reference(reset);
        return true;
    }

    void ItemsView::finish_bring()
    {
        ++requestGeneration;
        if (rendering) Media::CompositionTarget::Rendering(std::exchange(rendering, event_token{}));
        scrollId = -1;
        bringTarget = nullptr;
        if (!std::exchange(scrolling, false)) return;
        if (auto scroll = ScrollView())
        {
            scroll.HorizontalAnchorRatio(anchorX);
            scroll.VerticalAnchorRatio(anchorY);
        }
    }

    void ItemsView::retain_anchor()
    {
        // Allow post-scroll layout to settle before releasing the anchor.
        frames = navigating || !keys.empty() ? 1 : 4;
        if (rendering) return;
        rendering = Media::CompositionTarget::Rendering([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get(); view && --view->frames == 0)
            {
                view->finish_bring();
                view->drain_keys();
            }
        });
    }

    void ItemsView::StartBringItemIntoView(int32_t index, Xaml::BringIntoViewOptions const& options)
    {
        bring(index, options, true);
    }

    void ItemsView::bring(int32_t index, Xaml::BringIntoViewOptions const& options, bool strict)
    {
        const auto invalid = HRESULT_FROM_WIN32(ERROR_INVALID_OPERATION);
        auto part = repeater();
        if (!part || !part.ItemsSourceView())
        {
            if (strict) throw hresult_error(invalid, part ? L"ItemsSource does not have a value." : L"ItemsRepeater part is not available.");
            return;
        }
        if (index < 0 || index >= count())
        {
            if (strict) throw hresult_out_of_bounds(L"Index is out of bounds.");
            return;
        }
        finish_bring();
        auto generation = requestGeneration;
        auto target = part.GetOrCreateElement(index);
        auto scroll = ScrollView();
        try
        {
            if (scroll)
            {
                anchorX = scroll.HorizontalAnchorRatio();
                anchorY = scroll.VerticalAnchorRatio();
                scrolling = true;
                scroll.HorizontalAnchorRatio(NAN);
                scroll.VerticalAnchorRatio(NAN);
            }
            part.InvalidateMeasure();
            target.UpdateLayout();
            if (generation != requestGeneration) return;
            if (part != repeater() || index >= count())
            {
                finish_bring();
                if (strict) throw hresult_error(invalid, L"Index is out of bounds.");
                return;
            }
            if (part.GetElementIndex(target) != index)
            {
                target = part.GetOrCreateElement(index);
                if (part.GetElementIndex(target) != index)
                {
                    finish_bring();
                    if (strict) throw hresult_error(invalid, L"ItemsView is not parented.");
                    return;
                }
                if (options) options.AnimationDesired(false);
            }
            if (scroll)
            {
                scroll.HorizontalAnchorRatio(.5);
                scroll.VerticalAnchorRatio(.5);
                bringTarget = target;
            }
            if (options) target.StartBringIntoView(options);
            else target.StartBringIntoView();

            // A removed, collapsed, or detached target may never reach a presenter.
            // The routed request is queued first on this same dispatcher.
            auto release = [weak = get_weak(), generation]
            {
                if (auto view = weak.get(); view && view->requestGeneration == generation && view->scrollId < 0)
                {
                    view->finish_bring();
                    view->drain_keys();
                }
            };
            if (auto queue = DispatcherQueue(); !queue || !queue.TryEnqueue(release)) release();
        }
        catch (...)
        {
            if (generation == requestGeneration) finish_bring();
            throw;
        }
    }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    winrt::Windows::Foundation::Point ItemsViewTestHooks::GetKeyboardNavigationReferenceOffset(View const& view)
    {
        return view ? get_self<Xaml::Controls::implementation::ItemsView>(view)->reference() :
            winrt::Windows::Foundation::Point{ -1, -1 };
    }

    Xaml::Controls::ItemsRepeater ItemsViewTestHooks::GetItemsRepeaterPart(View const& view)
    {
        return view ? get_self<Xaml::Controls::implementation::ItemsView>(view)->repeater() : nullptr;
    }

    Xaml::Controls::SelectionModel ItemsViewTestHooks::GetSelectionModel(View const& view)
    {
        return view ? get_self<Xaml::Controls::implementation::ItemsView>(view)->model() : nullptr;
    }
}
