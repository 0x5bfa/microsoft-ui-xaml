// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/RepeatButton/RepeatButton.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RepeatButtonAutomationPeer/RepeatButtonAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    RepeatButton::RepeatButton()
    {
        initialize(PaddingDescriptor, box_value(Xaml::Thickness{ 11, 5, 11, 6 }));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
        initialize(BackgroundSizingDescriptor, box_value(Controls::BackgroundSizing::OuterBorderEdge));
        initialize(HorizontalAlignmentDescriptor, box_value(Xaml::HorizontalAlignment::Left));
        initialize(VerticalAlignmentDescriptor, box_value(Xaml::VerticalAlignment::Center));
    }

    RepeatButton::Peer RepeatButton::OnCreateAutomationPeer()
    {
        return Automation::Peers::RepeatButtonAutomationPeer(self().as<Primitives::RepeatButton>());
    }

    Object RepeatButton::initial(Property const& key)
    {
        if (&key == &ClickModeDescriptor) return box_value(Controls::ClickMode::Press);
        return ButtonBase::initial(key);
    }

    void RepeatButton::replacing(Property const& key, Object const& old, Object const& next)
    {
        if ((&key == &DelayDescriptor && unbox_value<int32_t>(next) < 0) ||
            (&key == &IntervalDescriptor && unbox_value<int32_t>(next) <= 0)) throw hresult_error(E_FAIL);
        ButtonBase::replacing(key, old, next);
    }

    bool RepeatButton::repeating()
    {
        return enabled() && IsPressed() && (pressedKey == Key::Space ||
            (IsPointerOver() && (m_pointerId || ClickMode() == Controls::ClickMode::Hover)));
    }

    void RepeatButton::schedule(int32_t delay)
    {
        if (!m_timer)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            m_timer = queue.CreateTimer();
            m_timer.IsRepeating(false);
            m_timer.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto button = weak.get(); button && button->repeating())
                {
                    button->schedule(button->Interval());
                    button->invoke();
                }
            });
        }
        m_timer.Interval(std::chrono::milliseconds(delay));
        m_timer.Start();
    }

    void RepeatButton::stop()
    {
        if (m_timer) m_timer.Stop();
    }

    void RepeatButton::replaced(Property const& key, Object const& old, Object const& next)
    {
        ButtonBase::replaced(key, old, next);
        if (&key == &IsPressedDescriptor || &key == &IsPointerOverDescriptor || &key == &IsEnabledDescriptor)
        {
            if (!Template()) update_state(true);
            if (!enabled()) m_pointerId.reset();
            if (!repeating()) stop();
            else if (!m_timer || !m_timer.IsRunning()) schedule(Delay());
        }
        if (&key == &FocusStateDescriptor || &key == &ActualThemeDescriptor) update_state(true);
    }

    void RepeatButton::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (e.Handled() || m_pointerId || !enabled() || ClickMode() == Controls::ClickMode::Hover) return;
        m_pointerId = e.Pointer().PointerId();
        ButtonBase::OnPointerPressed(e);
        if (!IsPressed()) m_pointerId.reset();
    }

    void RepeatButton::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointerId != e.Pointer().PointerId()) return;
        m_pointerId.reset();
        ButtonBase::OnPointerReleased(e);
    }

    void RepeatButton::OnPointerEntered(Input::PointerRoutedEventArgs const& e)
    {
        ButtonBase::OnPointerEntered(e);
        if (m_pointerId == e.Pointer().PointerId()) pressed(true);
    }

    void RepeatButton::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointerId != e.Pointer().PointerId()) return;
        m_pointerId.reset();
        ButtonBase::OnPointerCaptureLost(e);
    }

    void RepeatButton::OnLostFocus(Xaml::RoutedEventArgs const& e)
    {
        if (ClickMode() != Controls::ClickMode::Hover)
        {
            m_pointerId.reset();
            ButtonBase::OnLostFocus(e);
        }
    }

    void RepeatButton::changing_root(bool live)
    {
        if (!live)
        {
            stop();
            m_pointerId.reset();
            pressedKey = Key::None;
            pressed(false);
        }
        ButtonBase::changing_root(live);
    }

    void RepeatButton::update_state(bool transitions)
    {
        ButtonBase::update_state(transitions);
        if (!applied) return;
        if (!Template())
        {
            Controls::implementation::ProgressBrushes brushes(*this);
            hstring suffix = !enabled() ? L"Disabled" : IsPressed() ? L"Pressed" : IsPointerOver() ? L"PointerOver" : L"";
            auto alpha = static_cast<uint8_t>(!enabled() ? 77 : IsPressed() ? 110 : IsPointerOver() ? 128 : 179);
            brushes.set(BackgroundDescriptor, L"RepeatButtonBackground" + suffix,
                { alpha, 255, 255, 255 }, { static_cast<uint8_t>(alpha / 8), 255, 255, 255 });
            brushes.set(BorderBrushDescriptor, L"RepeatButtonBorderBrush" + suffix,
                { 36, 0, 0, 0 }, { 25, 255, 255, 255 });
            brushes.set(ForegroundDescriptor, L"RepeatButtonForeground" + suffix,
                { 228, 0, 0, 0 }, { 255, 255, 255, 255 });
            return;
        }
        auto focus = FocusState();
        VisualStateManager::GoToState(self().as<Controls::Control>(),
            !enabled() || focus == Xaml::FocusState::Unfocused ? L"Unfocused" :
            focus == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused", transitions);
    }

    int32_t RepeatButton::DefaultDelay() { return 500; }

    int32_t RepeatButton::DefaultInterval() { return 33; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_REPEATBUTTON
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RepeatButtonAutomationPeer/RepeatButtonAutomationPeer.cpp"
#undef WINUI_XAML_REPEATBUTTON
}
