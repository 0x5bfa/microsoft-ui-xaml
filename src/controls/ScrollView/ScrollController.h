// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // ScrollBar and AnnotatedScrollBar use the same request and completion
    // protocol. Keep the last requested value until the presenter acknowledges it.
    template<class D, class Base>
    struct ScrollControllerBase : Base
    {
        using Controller = Primitives::IScrollController;
        using Object = winrt::Windows::Foundation::IInspectable;
        using Position = winrt::Windows::Foundation::Numerics::float2;
        template<class T> using Handler = winrt::Windows::Foundation::TypedEventHandler<Controller, T>;

        bool CanScroll() { return canScroll; }
        bool IsScrollingWithMouse() { return dragging; }
        Primitives::IScrollControllerPanningInfo PanningInfo() { return nullptr; }
        void SetIsScrollable(bool value)
        {
            scrollable = value;
            update_scrollable();
        }
        void SetValues(double minOffset, double maxOffset, double offset, double page)
        {
            if (maxOffset < minOffset || page < 0) throw hresult_invalid_argument();
            minimum = minOffset;
            maximum = maxOffset;
            viewport = page;
            last = std::clamp(offset, minimum, maximum);
            if (pending.empty() || position < minimum || position > maximum) position = last;
            control().refresh_position();
            update_scrollable();
        }
        UI::Composition::CompositionAnimation GetScrollAnimation(int32_t, Position const&, Position const&,
            UI::Composition::CompositionAnimation const& standard) { return standard; }
        void NotifyRequestedScrollCompleted(int32_t id)
        {
            pending.erase(id);
            if (pending.empty() && last != position)
            {
                position = last;
                control().refresh_position();
            }
        }

        event_token CanScrollChanged(Handler<Object> const& handler)
        {
            return canChanged.add(handler);
        }
        void CanScrollChanged(event_token const& token) noexcept { canChanged.remove(token); }
        event_token IsScrollingWithMouseChanged(Handler<Object> const& handler)
        {
            return mouseChanged.add(handler);
        }
        void IsScrollingWithMouseChanged(event_token const& token) noexcept { mouseChanged.remove(token); }
        event_token ScrollToRequested(Handler<Primitives::ScrollControllerScrollToRequestedEventArgs> const& handler)
        {
            return toRequested.add(handler);
        }
        void ScrollToRequested(event_token const& token) noexcept { toRequested.remove(token); }
        event_token ScrollByRequested(Handler<Primitives::ScrollControllerScrollByRequestedEventArgs> const& handler)
        {
            return byRequested.add(handler);
        }
        void ScrollByRequested(event_token const& token) noexcept { byRequested.remove(token); }
        event_token AddScrollVelocityRequested(Handler<Primitives::ScrollControllerAddScrollVelocityRequestedEventArgs> const& handler)
        {
            return velocityRequested.add(handler);
        }
        void AddScrollVelocityRequested(event_token const& token) noexcept { velocityRequested.remove(token); }

    protected:
        double minimum{}, maximum{}, position{}, viewport{};
        bool dragging{};

        void update_scrollable()
        {
            auto next = scrollable && maximum > minimum && control().controller_enabled();
            if (canScroll == next) return;
            canScroll = next;
            canChanged(sender(), nullptr);
        }
        void drag(bool value)
        {
            if (value == dragging) return;
            dragging = value;
            mouseChanged(sender(), nullptr);
        }
        void request(double value, bool relative)
        {
            value = std::clamp(value, minimum, maximum);
            auto options = ScrollingScrollOptions(ScrollingAnimationMode::Disabled, ScrollingSnapPointsMode::Ignore);
            int32_t id = -1;
            BOOL animations = TRUE;
            if (relative) SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animations, 0);
            if (!relative)
            {
                Primitives::ScrollControllerScrollToRequestedEventArgs args(value, options);
                toRequested(sender(), args);
                id = args.CorrelationId();
            }
            else if (animations && velocityRequested)
            {
                // Velocity per pixel calibrated for a decay rate of 0.9995.
                auto delta = value - position;
                if (value == minimum) delta -= .001;
                else if (value == maximum) delta += .001;
                Primitives::ScrollControllerAddScrollVelocityRequestedEventArgs args(float(delta * 7.600855902349023), .9995f);
                velocityRequested(sender(), args);
                id = args.CorrelationId();
            }
            else
            {
                Primitives::ScrollControllerScrollByRequestedEventArgs args(value - position, options);
                byRequested(sender(), args);
                id = args.CorrelationId();
            }
            if (id != -1)
            {
                pending.insert(id);
                position = value;
            }
            control().refresh_position();
        }

    private:
        D& control() { return *static_cast<D*>(this); }
        Controller sender() { return this->get_strong().template as<Controller>(); }
        bool canScroll{}, scrollable{};
        double last{};
        std::set<int32_t> pending;
        event<Handler<Object>> canChanged;
        event<Handler<Object>> mouseChanged;
        event<Handler<Primitives::ScrollControllerScrollToRequestedEventArgs>> toRequested;
        event<Handler<Primitives::ScrollControllerScrollByRequestedEventArgs>> byRequested;
        event<Handler<Primitives::ScrollControllerAddScrollVelocityRequestedEventArgs>> velocityRequested;
    };
}
