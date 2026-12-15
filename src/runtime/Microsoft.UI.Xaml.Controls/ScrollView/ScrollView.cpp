// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollView/ScrollView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollView/ScrollController.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.mux.h"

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
}
