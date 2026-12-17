// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ScrollMetrics
    {
        double width{}, height{}, viewportWidth{}, viewportHeight{}, horizontal{}, vertical{};

        template<class View>
        static ScrollMetrics read(View const& view)
        {
            return { view.ScrollableWidth(), view.ScrollableHeight(), view.ViewportWidth(), view.ViewportHeight(),
                view.HorizontalOffset(), view.VerticalOffset() };
        }

        static double percent(double range, double offset)
        {
            return range > 0 ? std::clamp(100 * offset / range, 0., 100.) : -1.;
        }
        static double size(double range, double viewport)
        {
            return range > 0 ? 100 * viewport / (range + viewport) : 100.;
        }

        void notify(Peers::AutomationPeer const& peer, ScrollMetrics const& next) const
        {
            if (!peer) return;
            using Id = Automation::ScrollPatternIdentifiers;
            auto changed = [&](auto property, auto before, auto after)
            {
                if (before != after) peer.RaisePropertyChangedEvent(property(), box_value(before), box_value(after));
            };
            changed(Id::HorizontallyScrollableProperty, width > 0, next.width > 0);
            changed(Id::VerticallyScrollableProperty, height > 0, next.height > 0);
            changed(Id::HorizontalViewSizeProperty, size(width, viewportWidth), size(next.width, next.viewportWidth));
            changed(Id::VerticalViewSizeProperty, size(height, viewportHeight), size(next.height, next.viewportHeight));
            changed(Id::HorizontalScrollPercentProperty, percent(width, horizontal), percent(next.width, next.horizontal));
            changed(Id::VerticalScrollPercentProperty, percent(height, vertical), percent(next.height, next.vertical));
        }
    };

    template<class Base, class View>
    struct ScrollProvider : Base
    {
        explicit ScrollProvider(View const& control) { this->owner = control; }
        AutomationControlType GetAutomationControlTypeCore() override { return AutomationControlType::Pane; }
        winrt::Windows::Foundation::IInspectable GetPatternCore(PatternInterface const& pattern) override
        {
            if (pattern == PatternInterface::Scroll)
                return this->get_strong().template as<Automation::Provider::IScrollProvider>();
            return Base::GetPatternCore(pattern);
        }

        View view()
        {
            if (auto control = this->Owner().template try_as<View>()) return control;
            throw hresult_error(HRESULT(0x80040201)); // UIA_E_ELEMENTNOTAVAILABLE
        }
        bool HorizontallyScrollable() { return view().ScrollableWidth() > 0; }
        bool VerticallyScrollable() { return view().ScrollableHeight() > 0; }
        double HorizontalScrollPercent() { auto v = view(); return ScrollMetrics::percent(v.ScrollableWidth(), v.HorizontalOffset()); }
        double VerticalScrollPercent() { auto v = view(); return ScrollMetrics::percent(v.ScrollableHeight(), v.VerticalOffset()); }
        double HorizontalViewSize() { auto v = view(); return ScrollMetrics::size(v.ScrollableWidth(), v.ViewportWidth()); }
        double VerticalViewSize() { auto v = view(); return ScrollMetrics::size(v.ScrollableHeight(), v.ViewportHeight()); }

        void Scroll(Automation::ScrollAmount horizontal, Automation::ScrollAmount vertical)
        {
            using Amount = Automation::ScrollAmount;
            auto v = view();
            if (!this->IsEnabled()) throw hresult_error(HRESULT(0x80040200)); // UIA_E_ELEMENTNOTENABLED
            auto delta = [](Amount amount, double viewport, double range)
            {
                if (amount == Amount::NoAmount) return 0.;
                if (range <= 0) throw hresult_error(HRESULT(0x80131509)); // UIA_E_INVALIDOPERATION
                switch (amount)
                {
                case Amount::LargeDecrement: return -viewport;
                case Amount::LargeIncrement: return viewport;
                case Amount::SmallDecrement: return -16.;
                case Amount::SmallIncrement: return 16.;
                default: throw hresult_invalid_argument();
                }
            };
            auto x = delta(horizontal, v.ViewportWidth(), v.ScrollableWidth());
            auto y = delta(vertical, v.ViewportHeight(), v.ScrollableHeight());
            if (x || y) move(v, v.HorizontalOffset() + x, v.VerticalOffset() + y);
        }

        void SetScrollPercent(double horizontal, double vertical)
        {
            auto v = view();
            if (!this->IsEnabled()) throw hresult_error(HRESULT(0x80040200));
            auto target = [](double percent, double range, double current)
            {
                if (percent == -1) return current;
                if (range <= 0) throw hresult_error(HRESULT(0x80131509));
                if (!(percent >= 0 && percent <= 100)) throw hresult_invalid_argument();
                return range * percent / 100;
            };
            if (horizontal != -1 || vertical != -1)
                move(v, target(horizontal, v.ScrollableWidth(), v.HorizontalOffset()),
                    target(vertical, v.ScrollableHeight(), v.VerticalOffset()));
        }

    private:
        static void move(View const& v, double x, double y)
        {
            if constexpr (std::is_same_v<View, Controls::ScrollViewer>) v.ChangeView(x, y, nullptr, true);
            else v.ScrollTo(x, y, Controls::ScrollingScrollOptions(Controls::ScrollingAnimationMode::Disabled,
                Controls::ScrollingSnapPointsMode::Ignore));
        }
    };
}
