// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollView/ScrollView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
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
}
