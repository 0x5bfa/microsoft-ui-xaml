// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/FlipView/FlipView.mux.h"
#include "controls/FlipViewItem/FlipViewItem.mux.h"
#include "controls/ItemsPresenter/ItemsPresenter.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    FlipView::Peer FlipView::OnCreateAutomationPeer()
    {
        return Automation::Peers::FlipViewAutomationPeer(self().as<Controls::FlipView>());
    }

    void FlipView::replaced(Property const& key, Object const& old, Object const& value)
    {
        bool rebuild = &key == &ItemsPanelDescriptor && applied && !Template();
        if (&key == &TemplateDescriptor || rebuild) stop_animation();
        Selector::replaced(key, old, value);
        if (rebuild) OnApplyTemplate();
        if (&key == &IsEnabledDescriptor) update_state(true);
    }

    void FlipView::items_changed(Change const& change)
    {
        stop_animation();
        auto previous = SelectedIndex();
        Selector::items_changed(change);
        auto count = int32_t(Items().Size());
        if (count)
        {
            auto current = SelectedIndex();
            if (current < 0) select_only(std::clamp(previous, 0, count - 1));
            else if (previous >= 0 && current > previous) select_only(std::min(previous, count - 1));
        }
        update_state(false);
    }

    void FlipView::selection_changed(int32_t previous, int32_t current)
    {
        focusedIndex = current;
        align_page(previous >= 0 && UseTouchAnimationsForAllNavigation());
        update_state(true);
        InvalidateArrange();
    }

    void FlipView::resize_page(Element const& page)
    {
        auto target = get_self<FrameworkElement>(page);
        auto margin = page.Margin();
        auto w = std::max(0., pageSize.Width - margin.Left - margin.Right);
        auto h = std::max(0., pageSize.Height - margin.Top - margin.Bottom);
        target->update(WidthDescriptor, Source::Inherited, std::isfinite(w) ? std::optional{ box_value(w) } : std::nullopt);
        target->update(HeightDescriptor, Source::Inherited, std::isfinite(h) ? std::optional{ box_value(h) } : std::nullopt);
    }

    void FlipView::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        Selector::PrepareContainerForItemOverride(container, item);
        if (auto page = container.try_as<Element>()) resize_page(page);
    }

    void FlipView::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (auto page = container.try_as<Element>())
        {
            auto target = get_self<FrameworkElement>(page);
            target->update(WidthDescriptor, Source::Inherited, std::nullopt);
            target->update(HeightDescriptor, Source::Inherited, std::nullopt);
        }
        Selector::ClearContainerForItemOverride(container, item);
    }

    FlipView::Visual FlipView::default_content()
    {
        Controls::Grid root;
        get_self<FrameworkElement>(root.as<Element>())->scopeRoot = true;
        Controls::ScrollViewer scroll;
        scroll.Name(L"ScrollingHost");
        scroll.IsTabStop(false);
        scroll.HorizontalScrollBarVisibility(Controls::ScrollBarVisibility::Hidden);
        scroll.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Hidden);
        scroll.HorizontalSnapPointsType(Controls::SnapPointsType::MandatorySingle);
        scroll.VerticalSnapPointsType(Controls::SnapPointsType::MandatorySingle);
        auto pages = ItemsControl::default_content();
        if (!ItemsPanel())
        {
            auto stack = pages.as<Controls::StackPanel>();
            stack.Orientation(Controls::Orientation::Horizontal);
            stack.AreScrollSnapPointsRegular(true);
        }
        scroll.Content(pages);
        root.Children().Append(scroll);
        for (int i = 0; i < 4; ++i)
        {
            Controls::Button button;
            bool next = i % 2 != 0;
            button.IsTabStop(false);
            button.Name(i < 2 ? (next ? L"NextButtonHorizontal" : L"PreviousButtonHorizontal") :
                (next ? L"NextButtonVertical" : L"PreviousButtonVertical"));
            button.Content(box_value(i < 2 ? (next ? L"\u203a" : L"\u2039") : (next ? L"\u2304" : L"\u2303")));
            button.HorizontalAlignment(i >= 2 ? Xaml::HorizontalAlignment::Center :
                next ? Xaml::HorizontalAlignment::Right : Xaml::HorizontalAlignment::Left);
            button.VerticalAlignment(i < 2 ? Xaml::VerticalAlignment::Center :
                next ? Xaml::VerticalAlignment::Bottom : Xaml::VerticalAlignment::Top);
            root.Children().Append(button);
        }
        return root;
    }

    void FlipView::OnApplyTemplate()
    {
        Selector::OnApplyTemplate();
        if (auto old = viewer.get()) old.ViewChanged(viewToken);
        auto scroll = GetTemplateChild(L"ScrollingHost").try_as<Controls::ScrollViewer>();
        viewer = scroll;
        if (scroll)
            viewToken = scroll.ViewChanged([weak = get_weak()](auto const&, Controls::ScrollViewerViewChangedEventArgs const& args)
            {
                if (!args.IsIntermediate()) if (auto view = weak.get()) view->scrolled();
            });
        wchar_t const* names[]{ L"PreviousButtonHorizontal", L"NextButtonHorizontal",
            L"PreviousButtonVertical", L"NextButtonVertical" };
        for (int i = 0; i < 4; ++i)
        {
            if (auto old = buttons[i].get()) old.Click(clicks[i]);
            auto button = GetTemplateChild(names[i]).try_as<Primitives::ButtonBase>();
            buttons[i] = button;
            if (button)
                clicks[i] = button.Click([weak = get_weak(), step = i % 2 ? 1 : -1](auto const&, auto const&)
                {
                    if (auto view = weak.get())
                    {
                        view->move_page(view->SelectedIndex() + step, Xaml::FocusState::Pointer);
                        view->show_buttons();
                    }
                });
        }
        update_state(false);
    }

    bool FlipView::vertical()
    {
        auto hostPanel = ItemsPanelRoot();
        if (auto stack = hostPanel.try_as<Controls::StackPanel>()) return stack.Orientation() == Controls::Orientation::Vertical;
        if (auto stack = hostPanel.try_as<Controls::ItemsStackPanel>()) return stack.Orientation() == Controls::Orientation::Vertical;
        if (auto stack = hostPanel.try_as<Controls::VirtualizingStackPanel>()) return stack.Orientation() == Controls::Orientation::Vertical;
        return false;
    }

    Primitives::ButtonBase FlipView::navigation_button(bool next)
    {
        return buttons[(vertical() ? 2 : 0) + int(next)].get();
    }

    void FlipView::show_buttons()
    {
        if (!IsEnabled()) return;
        if (!show)
        {
            show = true;
            update_state(true);
        }
        if (!hideTimer)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            hideTimer = queue.CreateTimer();
            hideTimer.IsRepeating(false);
            hideTimer.Interval(std::chrono::seconds(3));
            hideTimer.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto view = weak.get())
                {
                    view->show = false;
                    view->update_state(true);
                }
            });
        }
        hideTimer.Start();
    }

    void FlipView::update_state(bool transitions)
    {
        auto current = SelectedIndex();
        auto count = int32_t(Items().Size());
        bool down = vertical();
        for (int i = 0; i < 4; ++i)
            if (auto button = buttons[i].get())
            {
                bool visible = show && IsEnabled() && down == (i >= 2) &&
                    (i % 2 ? current + 1 < count : current > 0);
                button.Visibility(visible ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            }
        if (Template())
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), !active ? L"Unfocused" :
                FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused", transitions);
    }

    FlipView::Size FlipView::MeasureOverride(Size const& available)
    {
        auto p = inset();
        pageSize = { float(std::max(0., available.Width - p.Left - p.Right)),
            float(std::max(0., available.Height - p.Top - p.Bottom)) };
        for (auto const& slot : slots)
            if (slot) resize_page(slot->container.get().as<Element>());
        if (auto scroll = viewer.get(); scroll && !Template())
        {
            scroll.HorizontalScrollMode(vertical() ? ScrollMode::Disabled : ScrollMode::Enabled);
            scroll.VerticalScrollMode(vertical() ? ScrollMode::Enabled : ScrollMode::Disabled);
        }
        return Selector::MeasureOverride(available);
    }

    FlipView::Size FlipView::ArrangeOverride(Size const& size)
    {
        auto result = Selector::ArrangeOverride(size);
        if (!animationTimer && !contact) align_page(false);
        update_state(false);
        return result;
    }

    void FlipView::align_page(bool animate)
    {
        auto scroll = viewer.get();
        auto index = SelectedIndex();
        if (!scroll || index < 0 || aligning || contact) return;
        stop_animation();
        bool down = vertical();
        animationFrom = down ? scroll.VerticalOffset() : scroll.HorizontalOffset();
        animationTo = index * (down ? scroll.ViewportHeight() : scroll.ViewportWidth());
        BOOL enabled = TRUE;
        if (animate) SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        if (animate && enabled && IsLoaded() && animationTo != animationFrom && DispatcherQueue())
        {
            animationTimer = DispatcherQueue().CreateTimer();
            animationTimer.Interval(std::chrono::milliseconds(16));
            animationTimer.IsRepeating(true);
            animationTimer.Tick([weak = get_weak()](auto const& timer, auto const&)
            {
                if (auto view = weak.get(); view && view->animationTimer == timer) view->animation_tick();
                else timer.Stop();
            });
            animationStart = std::chrono::steady_clock::now();
            animationTimer.Start();
            return;
        }
        aligning = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ aligning };
        scroll.ChangeView(down ? 0. : animationTo, down ? animationTo : 0., nullptr, true);
    }

    void FlipView::stop_animation()
    {
        if (auto timer = std::exchange(animationTimer, nullptr)) timer.Stop();
    }

    void FlipView::animation_tick()
    {
        auto scroll = viewer.get();
        if (!scroll || !IsLoaded()) { stop_animation(); return; }
        auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - animationStart).count();
        double remaining = std::max(0., 1. - elapsed / .25);
        double offset = animationTo + (animationFrom - animationTo) * remaining * remaining * remaining;
        aligning = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ aligning };
        if (vertical()) scroll.ChangeView(nullptr, offset, nullptr, true);
        else scroll.ChangeView(offset, nullptr, nullptr, true);
        if (remaining == 0) stop_animation();
    }

    void FlipView::scrolled()
    {
        auto scroll = viewer.get();
        if (!scroll || aligning || arranging || contact || !Items().Size()) return;
        stop_animation();
        bool down = vertical();
        double length = down ? scroll.ViewportHeight() : scroll.ViewportWidth();
        double offset = down ? scroll.VerticalOffset() : scroll.HorizontalOffset();
        if (length <= 0) return;
        auto index = std::clamp(int32_t(std::round(offset / length)), 0, int32_t(Items().Size() - 1));
        if (index != SelectedIndex()) select_only(index);
        else align_page(true);
    }

    bool FlipView::move_page(int32_t index, Xaml::FocusState state)
    {
        if (!IsEnabled() || !selectable(index) || index == SelectedIndex()) return false;
        select_only(index);
        if (SelectedIndex() != index) return false;
        if (auto target = ContainerFromIndex(index).try_as<Visual>()) target.Focus(state);
        return true;
    }

    void FlipView::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        Selector::OnGotFocus(args);
        if (args.OriginalSource() == self() && SelectedIndex() >= 0)
            focus_item(SelectedIndex(), FocusState());
    }

    void FlipView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        if (args.Handled()) return;
        auto key = args.Key();
        if (vertical() && (key == Key::GamepadLeftShoulder || key == Key::GamepadRightShoulder)) return;
        if (!vertical() && (key == Key::GamepadLeftTrigger || key == Key::GamepadRightTrigger)) return;
        int32_t index = SelectedIndex();
        if (key == Key::PageUp || key == Key::GamepadLeftTrigger || key == Key::GamepadLeftShoulder) --index;
        else if (key == Key::PageDown || key == Key::GamepadRightTrigger || key == Key::GamepadRightShoulder) ++index;
        else index = navigate(key, index);
        if (move_page(index, Xaml::FocusState::Keyboard)) args.Handled(true);
    }

    void FlipView::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Handled() || (GetKeyState(VK_CONTROL) & 0x8000)) return;
        auto delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (!delta) return;
        auto direction = delta > 0 ? -1 : 1;
        auto now = GetTickCount64();
        bool flip = wheelDirection != direction || now - wheelTime > 200;
        wheelTime = now;
        wheelDirection = direction;
        if (!flip || move_page(SelectedIndex() + direction, Xaml::FocusState::Pointer)) args.Handled(true);
    }

    void FlipViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch)
        {
            if (auto view = selector.get().try_as<Controls::FlipView>(); view && IsEnabled())
                get_self<FlipView>(view)->OnPointerPressed(args);
            return;
        }
        SelectorItem::OnPointerPressed(args);
    }

    void FlipView::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch) { show_buttons(); return; }
        if (hideTimer) hideTimer.Stop();
        show = false;
        update_state(false);
    }

    void FlipView::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        auto scroll = viewer.get();
        if (!scroll || contact || !IsEnabled() || args.Handled() ||
            args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch) return;
        if (!CapturePointer(args.Pointer())) return;
        stop_animation();
        auto point = args.GetCurrentPoint(self()).Position();
        panStart = vertical() ? point.Y : point.X;
        panOffset = vertical() ? scroll.VerticalOffset() : scroll.HorizontalOffset();
        contact = args.Pointer().PointerId();
        args.Handled(true);
    }

    void FlipView::OnPointerMoved(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch) { show_buttons(); return; }
        auto scroll = viewer.get();
        if (!scroll || contact != args.Pointer().PointerId()) return;
        auto point = args.GetCurrentPoint(self()).Position();
        if (vertical()) scroll.ChangeView(nullptr, panOffset + panStart - point.Y, nullptr, true);
        else
        {
            auto sign = FlowDirection() == Xaml::FlowDirection::RightToLeft ? -1 : 1;
            scroll.ChangeView(panOffset + sign * (panStart - point.X), nullptr, nullptr, true);
        }
        args.Handled(true);
    }

    void FlipView::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        if (contact != args.Pointer().PointerId()) return;
        auto point = args.GetCurrentPoint(self()).Position();
        auto distance = panStart - (vertical() ? point.Y : point.X);
        if (!vertical() && FlowDirection() == Xaml::FlowDirection::RightToLeft) distance = -distance;
        if (std::abs(distance) >= 24)
            move_page(SelectedIndex() + (distance > 0 ? 1 : -1), Xaml::FocusState::Pointer);
        else if (auto page = ContainerFromIndex(SelectedIndex()).try_as<Visual>()) page.Focus(Xaml::FocusState::Pointer);
        contact.reset();
        align_page(true);
        ReleasePointerCapture(args.Pointer());
        args.Handled(true);
    }

    void FlipView::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& args)
    {
        if (contact != args.Pointer().PointerId()) return;
        contact.reset();
        align_page(true);
    }

    void FlipView::OnManipulationCompleted(Input::ManipulationCompletedRoutedEventArgs const& args)
    {
        if (args.Handled()) return;
        auto delta = args.Cumulative().Translation;
        auto distance = vertical() ? delta.Y : delta.X;
        if (!vertical() && FlowDirection() == Xaml::FlowDirection::RightToLeft) distance = -distance;
        if (std::abs(distance) >= 24 && move_page(SelectedIndex() + (distance < 0 ? 1 : -1), Xaml::FocusState::Pointer))
            args.Handled(true);
    }
}
