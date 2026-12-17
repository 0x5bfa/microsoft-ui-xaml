// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollBar/ScrollBar.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollBar/ScrollEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ScrollBarAutomationPeer/ScrollBarAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollBar::Peer ScrollBar::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::ScrollBarAutomationPeer>(self().as<Primitives::ScrollBar>());
    }

    void ScrollBar::OnApplyTemplate()
    {
        attach(horizontal, L"Horizontal");
        attach(vertical, L"Vertical");
        track(RenderSize());
    }

    void ScrollBar::attach(Parts& parts, hstring const& prefix)
    {
        parts = {};
        parts.root = GetTemplateChild(prefix + L"Root").try_as<Element>();
        parts.panning = GetTemplateChild(prefix + L"PanningRoot").try_as<Element>();
        parts.indicator = GetTemplateChild(prefix + L"PanningThumb").try_as<Element>();
        auto weak = get_weak();
        using AP = Automation::AutomationProperties;
        bool isHorizontal = &parts == &horizontal;
        if (auto thumb = GetTemplateChild(prefix + L"Thumb").try_as<Primitives::Thumb>())
        {
            if (AP::GetName(thumb).empty())
                AP::SetName(thumb, isHorizontal ? mux::runtime::localized_string(5297, L"Horizontal Thumb") :
                    mux::runtime::localized_string(5302, L"Vertical Thumb"));
            parts.thumb = thumb;
            parts.started = thumb.DragStarted(auto_revoke, [weak](auto&&, auto&&)
            {
                if (auto bar = weak.get()) bar->dragValue = bar->Value();
            });
            parts.delta = thumb.DragDelta(auto_revoke, [weak](auto&&, Primitives::DragDeltaEventArgs const& args)
            {
                if (auto bar = weak.get(); bar && bar->travel > 0)
                {
                    auto delta = bar->Orientation() == Controls::Orientation::Horizontal ?
                        args.HorizontalChange() : args.VerticalChange();
                    bar->dragValue += delta * (bar->Maximum() - bar->Minimum()) / bar->travel;
                    bar->change(ScrollEventType::ThumbTrack, bar->dragValue);
                }
            });
            parts.completed = thumb.DragCompleted(auto_revoke, [weak](auto&&, auto&&)
            {
                if (auto bar = weak.get()) bar->change(ScrollEventType::EndScroll, bar->Value());
            });
        }
        constexpr wchar_t const* names[]{ L"SmallDecrease", L"SmallIncrease", L"LargeDecrease", L"LargeIncrease" };
        for (int index = 0; index < 4; ++index)
        {
            auto button = GetTemplateChild(prefix + names[index]).try_as<Primitives::RepeatButton>();
            if (!button) continue;
            if (AP::GetName(button).empty())
            {
                // Same order as the template part names and ScrollEventType.
                static constexpr uint32_t ids[]{ 5296, 5294, 5295, 5293, 5301, 5299, 5300, 5298 };
                static constexpr wchar_t const* labels[]{
                    L"Horizontal Small Decrease", L"Horizontal Small Increase", L"Horizontal Large Decrease", L"Horizontal Large Increase",
                    L"Vertical Small Decrease", L"Vertical Small Increase", L"Vertical Large Decrease", L"Vertical Large Increase"
                };
                auto part = index + (isHorizontal ? 0 : 4);
                AP::SetName(button, mux::runtime::localized_string(ids[part], labels[part]));
            }
            parts.buttons[index] = button;
            parts.clicks[index] = button.Click(auto_revoke, [weak, kind = ScrollEventType(index)](auto&&, auto&&)
            {
                if (auto bar = weak.get()) bar->step(kind);
            });
        }
    }

    void ScrollBar::step(ScrollEventType kind)
    {
        auto delta = kind == ScrollEventType::SmallDecrement || kind == ScrollEventType::SmallIncrement ?
            SmallChange() : LargeChange();
        change(kind, Value() + (kind == ScrollEventType::SmallDecrement || kind == ScrollEventType::LargeDecrement ?
            -delta : delta));
    }

    void ScrollBar::change(ScrollEventType kind, double value)
    {
        if (!IsEnabled() || Maximum() < Minimum()) return;
        auto next = std::clamp(value, Minimum(), Maximum());
        if (next == Value() && kind != ScrollEventType::EndScroll) return;
        if (next != Value()) Value(next);
        auto args = make_self<ScrollEventArgs>(kind, Value());
        args->original.set(self());
        raise<Primitives::ScrollEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollBar.Scroll",
            self(), args.as<Primitives::ScrollEventArgs>());
    }

    void ScrollBar::track(Size size)
    {
        bool x = Orientation() == Controls::Orientation::Horizontal;
        auto& parts = x ? horizontal : vertical;
        auto& inactive = x ? vertical : horizontal;
        if (auto part = inactive.root.get()) part.Visibility(Xaml::Visibility::Collapsed);
        if (auto part = inactive.panning.get()) part.Visibility(Xaml::Visibility::Collapsed);
        if (auto part = parts.root.get()) part.Visibility(Xaml::Visibility::Visible);
        if (auto part = parts.panning.get()) part.Visibility(Xaml::Visibility::Visible);
        double length = x ? size.Width : size.Height;
        auto range = std::max(0., Maximum() - Minimum());
        auto ratio = range > 0 ? std::clamp((Value() - Minimum()) / range, 0., 1.) : 0.;
        auto viewport = std::max(0., ViewportSize());
        auto fraction = range > 0 ? viewport / (range + viewport) : 1.;
        auto resize = [x](Element const& part, double extent)
        {
            if (x) part.Width(extent);
            else part.Height(extent);
        };
        if (auto part = parts.indicator.get())
        {
            auto extent = std::min(length, std::max(length * fraction, x ? part.MinWidth() : part.MinHeight()));
            resize(part, extent);
            auto offset = float((length - extent) * ratio);
            part.Translation({ x ? offset : 0.f, x ? 0.f : offset, 0 });
        }
        for (int i = 0; i < 2; ++i)
            if (auto button = parts.buttons[i].get())
            {
                auto desired = button.DesiredSize();
                length -= x ? desired.Width : desired.Height;
            }
        length = std::max(0., length);
        travel = 0;
        if (auto thumb = parts.thumb.get())
        {
            auto extent = std::max(length * fraction, x ? thumb.MinWidth() : thumb.MinHeight());
            thumb.Visibility(range > 0 && extent <= length ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            resize(thumb, extent);
            travel = std::max(0., length - extent);
        }
        if (auto part = parts.buttons[2].get()) resize(part, ratio * travel);
    }

    ScrollBar::Size ScrollBar::ArrangeOverride(Size const& size)
    {
        track(size);
        return RangeBase::ArrangeOverride(size);
    }

    void ScrollBar::replaced(Property const& key, Object const& old, Object const& value)
    {
        RangeBase::replaced(key, old, value);
        if (&key == &OrientationDescriptor || &key == &MinimumDescriptor || &key == &MaximumDescriptor ||
            &key == &ValueDescriptor || &key == &ViewportSizeDescriptor) track(RenderSize());
        if (&key == &IndicatorModeDescriptor || &key == &IsEnabledDescriptor) update_state(true);
        if (&key == &ValueDescriptor)
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::RangeValuePatternIdentifiers::ValueProperty(), old, value);
    }

    void ScrollBar::OnPointerEntered(Input::PointerRoutedEventArgs const&) { over = true; update_state(true); }
    void ScrollBar::OnPointerExited(Input::PointerRoutedEventArgs const&) { over = false; update_state(true); }

    void ScrollBar::update_state(bool transitions)
    {
        auto control = self().as<Controls::Control>();
        VisualStateManager::GoToState(control, !IsEnabled() ? L"Disabled" : over ? L"PointerOver" : L"Normal", transitions);
        if (IndicatorMode() == ScrollingIndicatorMode::None)
            VisualStateManager::GoToState(control, L"NoIndicator", transitions);
        else if (IndicatorMode() != ScrollingIndicatorMode::TouchIndicator ||
            !VisualStateManager::GoToState(control, L"TouchIndicator", transitions))
            VisualStateManager::GoToState(control, L"MouseIndicator", transitions);
        VisualStateManager::GoToState(control, IsEnabled() && over ? L"Expanded" : L"Collapsed", transitions);
    }

    void ScrollBar::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = mux::runtime::Key;
        if (!IsEnabled()) return;
        switch (args.Key())
        {
        case Key::Down: case Key::Right: step(ScrollEventType::SmallIncrement); break;
        case Key::Up: case Key::Left: step(ScrollEventType::SmallDecrement); break;
        case Key::PageDown: step(ScrollEventType::LargeIncrement); break;
        case Key::PageUp: step(ScrollEventType::LargeDecrement); break;
        case Key::Home: change(ScrollEventType::First, Minimum()); break;
        case Key::End: change(ScrollEventType::Last, Maximum()); break;
        default: return;
        }
        args.Handled(true);
    }

    Controls::Orientation ScrollBar::DefaultOrientation() { return Controls::Orientation::Vertical; }
}
