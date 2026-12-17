// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_SCROLLVIEWOPERATIONS)
    double ScrollView::HorizontalOffset()
    {
        auto part = ScrollPresenter();
        return part ? part.HorizontalOffset() : 0.;
    }

    double ScrollView::VerticalOffset()
    {
        auto part = ScrollPresenter();
        return part ? part.VerticalOffset() : 0.;
    }

    float ScrollView::ZoomFactor()
    {
        auto part = ScrollPresenter();
        return part ? part.ZoomFactor() : 0.f;
    }

    double ScrollView::ExtentWidth()
    {
        auto part = ScrollPresenter();
        return part ? part.ExtentWidth() : 0.;
    }

    double ScrollView::ExtentHeight()
    {
        auto part = ScrollPresenter();
        return part ? part.ExtentHeight() : 0.;
    }

    double ScrollView::ViewportWidth()
    {
        auto part = ScrollPresenter();
        return part ? part.ViewportWidth() : 0.;
    }

    double ScrollView::ViewportHeight()
    {
        auto part = ScrollPresenter();
        return part ? part.ViewportHeight() : 0.;
    }

    double ScrollView::ScrollableWidth()
    {
        auto part = ScrollPresenter();
        return part ? part.ScrollableWidth() : 0.;
    }

    double ScrollView::ScrollableHeight()
    {
        auto part = ScrollPresenter();
        return part ? part.ScrollableHeight() : 0.;
    }

    ScrollingInteractionState ScrollView::State()
    {
        auto part = ScrollPresenter();
        return part ? part.State() : ScrollingInteractionState::Idle;
    }

    UI::Composition::CompositionPropertySet ScrollView::ExpressionAnimationSources()
    {
        auto part = ScrollPresenter();
        return part ? part.ExpressionAnimationSources() : nullptr;
    }

    ScrollView::Visual ScrollView::CurrentAnchor()
    {
        auto part = ScrollPresenter();
        return part ? part.CurrentAnchor() : nullptr;
    }

    int32_t ScrollView::ScrollTo(double x, double y, ScrollingScrollOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"ScrollTo");
        auto part = ScrollPresenter();
        return part ? part.ScrollTo(x, y, options) : -1;
    }

    int32_t ScrollView::ScrollBy(double dx, double dy, ScrollingScrollOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"ScrollBy");
        auto part = ScrollPresenter();
        return part ? part.ScrollBy(dx, dy, options) : -1;
    }

    int32_t ScrollView::AddScrollVelocity(Point const& velocity, Center const& decay)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"AddScrollVelocity");
        auto part = ScrollPresenter();
        return part ? part.AddScrollVelocity(velocity, decay) : -1;
    }

    int32_t ScrollView::ZoomTo(float factor, Center const& center, ScrollingZoomOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"ZoomTo");
        auto part = ScrollPresenter();
        return part ? part.ZoomTo(factor, center, options) : -1;
    }

    int32_t ScrollView::ZoomBy(float delta, Center const& center, ScrollingZoomOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"ZoomBy");
        auto part = ScrollPresenter();
        return part ? part.ZoomBy(delta, center, options) : -1;
    }

    int32_t ScrollView::AddZoomVelocity(float velocity, Center const& center, Decay const& decay)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"AddZoomVelocity");
        auto part = ScrollPresenter();
        return part ? part.AddZoomVelocity(velocity, center, decay) : -1;
    }

    void ScrollView::RegisterAnchorCandidate(Visual const& child)
    {
        auto part = ScrollPresenter();
        if (!part) throw hresult_error(HRESULT(0x80131509), L"ScrollView requires a ScrollPresenter part.");
        part.RegisterAnchorCandidate(child);
    }

    void ScrollView::UnregisterAnchorCandidate(Visual const& child)
    {
        auto part = ScrollPresenter();
        if (!part) throw hresult_error(HRESULT(0x80131509), L"ScrollView requires a ScrollPresenter part.");
        part.UnregisterAnchorCandidate(child);
    }

    void ScrollView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        auto part = ScrollPresenter();
        if (part && !args.Handled() && IsEnabled())
            get_self<Primitives::implementation::ScrollPresenter>(part)->class_KeyDown(args);
    }

    void ScrollView::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        over = args.Pointer().PointerDeviceType() != UI::Input::PointerDeviceType::Touch;
        indicators(!over);
    }

    void ScrollView::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        over = false;
        indicators(touchIndicator);
    }

    void ScrollView::indicators(bool touch)
    {
        touchIndicator = touch;
        showing = true;
        update_state(true);
        if (hide) hide.Stop();
        if (over || !DispatcherQueue()) return;
        if (!hide)
        {
            hide = DispatcherQueue().CreateTimer();
            hide.Interval(std::chrono::seconds(2));
            hide.IsRepeating(false);
            hide.Tick([weak = get_weak()](auto&&, auto&&)
            {
                if (auto view = weak.get())
                {
                    auto part = view->ScrollPresenter();
                    if (!part) return;
                    auto x = part.HorizontalScrollController(), y = part.VerticalScrollController();
                    if ((x && x.IsScrollingWithMouse()) || (y && y.IsScrollingWithMouse())) return;
                    view->showing = false;
                    view->update_state(true);
                }
            });
        }
        hide.Start();
    }

    void ScrollView::update_state(bool transitions)
    {
        using Indicator = Primitives::ScrollingIndicatorMode;
        auto alwaysVisible = autoHide && !autoHide.Value();
        auto mode = (!showing && !alwaysVisible) || !IsEnabled() ? Indicator::None :
            touchIndicator ? Indicator::TouchIndicator : Indicator::MouseIndicator;
        auto control = self().as<Controls::Control>();
        auto name = mode == Indicator::None ? L"NoIndicator" :
            mode == Indicator::TouchIndicator ? L"TouchIndicator" : L"MouseIndicator";
        mux::runtime::trace_control(*this, L"ScrollView", L"GoToState", true, name);
        VisualStateManager::GoToState(control, name, transitions);
        for (auto element : { horizontal.get(), vertical.get() })
            if (auto bar = element.try_as<Bar>()) bar.IndicatorMode(mode);
    }
#else
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollView/ScrollView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollView/ScrollController.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollBarController : ScrollControllerBase<ScrollBarController,
        implements<ScrollBarController, Primitives::IScrollController>>
    {
        explicit ScrollBarController(Primitives::ScrollBar const& value) : bar(value)
        {
            auto weak = get_weak();
            scroll = value.Scroll(auto_revoke, [weak](auto&&, Primitives::ScrollEventArgs const& args)
            {
                if (auto self = weak.get())
                {
                    using Kind = Primitives::ScrollEventType;
                    auto kind = args.ScrollEventType();
                    if (kind == Kind::EndScroll) { self->drag(false); return; }
                    if (!self->CanScroll() && kind != Kind::ThumbPosition) { self->refresh_position(); return; }
                    if (kind == Kind::ThumbTrack) self->drag(true);
                    self->request(args.NewValue(), kind == Kind::SmallIncrement || kind == Kind::SmallDecrement ||
                        kind == Kind::LargeIncrement || kind == Kind::LargeDecrement);
                }
            });
            enabled = value.IsEnabledChanged(auto_revoke, [weak](auto&&, auto&&)
            {
                if (auto self = weak.get()) self->update_scrollable();
            });
        }

        bool controller_enabled()
        {
            auto value = bar.get();
            return value && value.IsEnabled();
        }
        void refresh_position()
        {
            if (auto value = bar.get())
            {
                if (minimum < value.Minimum()) value.Minimum(minimum);
                value.Maximum(maximum);
                value.Minimum(minimum);
                value.ViewportSize(viewport);
                value.LargeChange(viewport);
                value.SmallChange(std::max(1., viewport / 8));
                value.Value(position);
            }
        }
    private:
        weak_ref<Primitives::ScrollBar> bar;
        Primitives::ScrollBar::Scroll_revoker scroll;
        Controls::Control::IsEnabledChanged_revoker enabled;
    };

    ScrollView::Visual ScrollView::default_content()
    {
        Controls::Grid root;
        Presenter content;
        Bar across, down;
        across.Orientation(Controls::Orientation::Horizontal);
        across.VerticalAlignment(Xaml::VerticalAlignment::Bottom);
        down.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        root.Children().Append(content);
        root.Children().Append(across);
        root.Children().Append(down);
        fallback = content;
        horizontal = across;
        vertical = down;
        return root;
    }

    void ScrollView::detach()
    {
        auto part = ScrollPresenter();
        if (!part) return;
        horizontalMode.revoke();
        verticalMode.revoke();
        horizontalMouse.revoke();
        verticalMouse.revoke();
        onExtentChanged.revoke();
        onStateChanged.revoke();
        onViewChanged.revoke();
        onScrollAnimationStarting.revoke();
        onZoomAnimationStarting.revoke();
        onScrollCompleted.revoke();
        onZoomCompleted.revoke();
        onBringingIntoView.revoke();
        onAnchorRequested.revoke();
#if __has_include("Controls.ScrollingScrollStartingEventArgs.g.h")
        onScrollStarting.revoke();
        onZoomStarting.revoke();
#endif
        part.UnregisterPropertyChangedCallback(Presenter::ComputedHorizontalScrollModeProperty(), horizontalToken);
        part.UnregisterPropertyChangedCallback(Presenter::ComputedVerticalScrollModeProperty(), verticalToken);
        part.HorizontalScrollController(nullptr);
        part.VerticalScrollController(nullptr);
        get_self<Primitives::implementation::ScrollPresenter>(part)->update(
            Primitives::implementation::ScrollPresenter::ContentDescriptor, Source::Template, std::nullopt);
        update(ScrollPresenterDescriptor, Source::Inherited, Object{ nullptr });
    }

    void ScrollView::OnApplyTemplate()
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"OnApplyTemplate");
        detach();
        auto part = fallback.get();
        if (!part)
        {
            part = GetTemplateChild(L"PART_ScrollPresenter").try_as<Presenter>();
            horizontal = GetTemplateChild(L"PART_HorizontalScrollBar").try_as<Visual>();
            vertical = GetTemplateChild(L"PART_VerticalScrollBar").try_as<Visual>();
            separator = GetTemplateChild(L"PART_ScrollBarsSeparator").try_as<Visual>();
        }
        if (!part) return;
        update(ScrollPresenterDescriptor, Source::Inherited, part);
        template_binding(part, Presenter::ContentProperty(), ContentProperty());
        template_binding(part, Presenter::BackgroundProperty(), BackgroundProperty());
        template_binding(part, Presenter::ContentOrientationProperty(), ContentOrientationProperty());
        template_binding(part, Presenter::HorizontalScrollChainModeProperty(), HorizontalScrollChainModeProperty());
        template_binding(part, Presenter::VerticalScrollChainModeProperty(), VerticalScrollChainModeProperty());
        template_binding(part, Presenter::HorizontalScrollRailModeProperty(), HorizontalScrollRailModeProperty());
        template_binding(part, Presenter::VerticalScrollRailModeProperty(), VerticalScrollRailModeProperty());
        template_binding(part, Presenter::HorizontalScrollModeProperty(), HorizontalScrollModeProperty());
        template_binding(part, Presenter::VerticalScrollModeProperty(), VerticalScrollModeProperty());
        template_binding(part, Presenter::ZoomChainModeProperty(), ZoomChainModeProperty());
        template_binding(part, Presenter::ZoomModeProperty(), ZoomModeProperty());
        template_binding(part, Presenter::IgnoredInputKindsProperty(), IgnoredInputKindsProperty());
        template_binding(part, Presenter::MinZoomFactorProperty(), MinZoomFactorProperty());
        template_binding(part, Presenter::MaxZoomFactorProperty(), MaxZoomFactorProperty());
        template_binding(part, Presenter::HorizontalAnchorRatioProperty(), HorizontalAnchorRatioProperty());
        template_binding(part, Presenter::VerticalAnchorRatioProperty(), VerticalAnchorRatioProperty());
#if __has_include("Controls.ScrollingScrollStartingEventArgs.g.h")
        template_binding(part, Presenter::CanContentRenderOutsideBoundsProperty(), CanContentRenderOutsideBoundsProperty());
#endif
        auto weak = get_weak();
        auto changed = [weak](auto&&, auto&&) { if (auto view = weak.get()) view->sync(); };
        horizontalToken = part.RegisterPropertyChangedCallback(Presenter::ComputedHorizontalScrollModeProperty(), changed);
        verticalToken = part.RegisterPropertyChangedCallback(Presenter::ComputedVerticalScrollModeProperty(), changed);
        attach(horizontal.get(), true);
        attach(vertical.get(), false);
        onExtentChanged = part.ExtentChanged(auto_revoke, [weak](auto&&, Object const& args)
        {
            if (auto view = weak.get())
            {
                view->sync();
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Object>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ExtentChanged", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onStateChanged = part.StateChanged(auto_revoke, [weak](auto&&, Object const& args)
        {
            if (auto view = weak.get())
            {
                view->sync();
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Object>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.StateChanged", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onViewChanged = part.ViewChanged(auto_revoke, [weak](auto&&, Object const& args)
        {
            if (auto view = weak.get())
            {
                view->sync();
                view->indicators(!view->over);
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Object>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ViewChanged", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onScrollAnimationStarting = part.ScrollAnimationStarting(auto_revoke, [weak](auto&&, Controls::ScrollingScrollAnimationStartingEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingScrollAnimationStartingEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ScrollAnimationStarting", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onZoomAnimationStarting = part.ZoomAnimationStarting(auto_revoke, [weak](auto&&, Controls::ScrollingZoomAnimationStartingEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingZoomAnimationStartingEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ZoomAnimationStarting", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onScrollCompleted = part.ScrollCompleted(auto_revoke, [weak](auto&&, Controls::ScrollingScrollCompletedEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingScrollCompletedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ScrollCompleted", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onZoomCompleted = part.ZoomCompleted(auto_revoke, [weak](auto&&, Controls::ScrollingZoomCompletedEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingZoomCompletedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ZoomCompleted", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onBringingIntoView = part.BringingIntoView(auto_revoke, [weak](auto&&, Controls::ScrollingBringingIntoViewEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingBringingIntoViewEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.BringingIntoView", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onAnchorRequested = part.AnchorRequested(auto_revoke, [weak](auto&&, Controls::ScrollingAnchorRequestedEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingAnchorRequestedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.AnchorRequested", view->self().as<Controls::ScrollView>(), args);
            }
        });
#if __has_include("Controls.ScrollingScrollStartingEventArgs.g.h")
        onScrollStarting = part.ScrollStarting(auto_revoke, [weak](auto&&, Controls::ScrollingScrollStartingEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingScrollStartingEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ScrollStarting", view->self().as<Controls::ScrollView>(), args);
            }
        });
        onZoomStarting = part.ZoomStarting(auto_revoke, [weak](auto&&, Controls::ScrollingZoomStartingEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                view->raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollView, Controls::ScrollingZoomStartingEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollView.ZoomStarting", view->self().as<Controls::ScrollView>(), args);
            }
        });
#endif
        sync();
    }

    void ScrollView::attach(Visual const& element, bool across)
    {
        if (!element) return;
        auto controller = element.try_as<Controller>();
        if (!controller)
        {
            auto bar = element.try_as<Bar>();
            if (!bar) return;
            bar.Orientation(across ? Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
            controller = make<ScrollBarController>(bar);
        }
        auto mode = controller.CanScrollChanged(auto_revoke, [weak = get_weak()](auto&&, auto&&)
        {
            if (auto view = weak.get()) view->sync();
        });
        auto mouse = controller.IsScrollingWithMouseChanged(auto_revoke, [weak = get_weak()](auto&&, auto&&)
        {
            if (auto view = weak.get()) view->indicators(false);
        });
        if (across)
        {
            horizontalMode = std::move(mode);
            horizontalMouse = std::move(mouse);
            ScrollPresenter().HorizontalScrollController(controller);
        }
        else
        {
            verticalMode = std::move(mode);
            verticalMouse = std::move(mouse);
            ScrollPresenter().VerticalScrollController(controller);
        }
    }

    void ScrollView::sync()
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"UpdateScrollControllers", true);
        auto part = ScrollPresenter();
        if (!part) return;
        using Mode = ScrollingScrollBarVisibility;
        auto visibility = [](Controller const& controller, Mode mode)
        {
            return mode == Mode::Visible || (mode == Mode::Auto && controller && controller.CanScroll()) ?
                Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
        };
        auto x = visibility(part.HorizontalScrollController(), HorizontalScrollBarVisibility());
        auto y = visibility(part.VerticalScrollController(), VerticalScrollBarVisibility());
        update(ComputedHorizontalScrollModeDescriptor, Source::Inherited, box_value(part.ComputedHorizontalScrollMode()));
        update(ComputedVerticalScrollModeDescriptor, Source::Inherited, box_value(part.ComputedVerticalScrollMode()));
        update(ComputedHorizontalScrollBarVisibilityDescriptor, Source::Inherited, box_value(x));
        update(ComputedVerticalScrollBarVisibilityDescriptor, Source::Inherited, box_value(y));
        if (auto item = horizontal.get()) item.Visibility(x);
        if (auto item = vertical.get()) item.Visibility(y);
        if (auto item = separator.get()) item.Visibility(x == Xaml::Visibility::Visible ? y : x);
    }

    void ScrollView::replacing(Property const& key, Object const& old, Object const& value)
    {
        Control::replacing(key, old, value);
        if (&key == &TemplateDescriptor)
        {
            detach();
            fallback = nullptr;
            horizontal = nullptr;
            vertical = nullptr;
            separator = nullptr;
        }
        if (&key == &HorizontalAnchorRatioDescriptor || &key == &VerticalAnchorRatioDescriptor)
            ValidateAnchorRatio(unbox_value<double>(value));
        if (&key == &MinZoomFactorDescriptor || &key == &MaxZoomFactorDescriptor)
            ValidateZoomFactoryBoundary(unbox_value<double>(value));
    }

    void ScrollView::replaced(Property const& key, Object const& old, Object const& value)
    {
        mux::runtime::trace_control(*this, L"ScrollView", L"OnPropertyChanged", true, key.name);
        Control::replaced(key, old, value);
        if (&key == &HorizontalScrollBarVisibilityDescriptor || &key == &VerticalScrollBarVisibilityDescriptor) sync();
        if (&key == &IsEnabledDescriptor) update_state(true);
    }

    ScrollingContentOrientation ScrollView::DefaultContentOrientation() { return ScrollingContentOrientation::Vertical; }

    ScrollingScrollBarVisibility ScrollView::DefaultHorizontalScrollBarVisibility() { return ScrollingScrollBarVisibility::Auto; }

    ScrollingScrollBarVisibility ScrollView::DefaultVerticalScrollBarVisibility() { return ScrollingScrollBarVisibility::Auto; }

    Xaml::Visibility ScrollView::DefaultComputedHorizontalScrollBarVisibility() { return Xaml::Visibility::Collapsed; }

    Xaml::Visibility ScrollView::DefaultComputedVerticalScrollBarVisibility() { return Xaml::Visibility::Collapsed; }

    ScrollingChainMode ScrollView::DefaultHorizontalScrollChainMode() { return ScrollingChainMode::Auto; }

    ScrollingChainMode ScrollView::DefaultVerticalScrollChainMode() { return ScrollingChainMode::Auto; }

    ScrollingRailMode ScrollView::DefaultHorizontalScrollRailMode() { return ScrollingRailMode::Enabled; }

    ScrollingRailMode ScrollView::DefaultVerticalScrollRailMode() { return ScrollingRailMode::Enabled; }

    ScrollingChainMode ScrollView::DefaultZoomChainMode() { return ScrollingChainMode::Auto; }

    ScrollingInputKinds ScrollView::DefaultIgnoredInputKinds() { return ScrollingInputKinds::None; }

    double ScrollView::DefaultHorizontalAnchorRatio() { return 0.; }

    double ScrollView::DefaultVerticalAnchorRatio() { return 0.; }

    bool ScrollView::DefaultCanContentRenderOutsideBounds() { return false; }

    ScrollingScrollMode ScrollView::DefaultHorizontalScrollMode() { return ScrollingScrollMode::Auto; }

    ScrollingScrollMode ScrollView::DefaultVerticalScrollMode() { return ScrollingScrollMode::Auto; }

    ScrollingScrollMode ScrollView::DefaultComputedHorizontalScrollMode() { return ScrollingScrollMode::Disabled; }

    ScrollingScrollMode ScrollView::DefaultComputedVerticalScrollMode() { return ScrollingScrollMode::Disabled; }

    ScrollingZoomMode ScrollView::DefaultZoomMode() { return ScrollingZoomMode::Disabled; }

    double ScrollView::DefaultMinZoomFactor() { return .1; }

    double ScrollView::DefaultMaxZoomFactor() { return 10.; }

    void ScrollView::ValidateZoomFactoryBoundary(double value)
    {
        if (!std::isfinite(value)) throw hresult_invalid_argument(L"Zoom-factor boundary must be finite.");
    }

    void ScrollView::ValidateAnchorRatio(double value)
    {
        if (value < 0 || value > 1) throw hresult_invalid_argument(L"Anchor ratio must be NaN or between 0 and 1.");
    }
}
#endif
