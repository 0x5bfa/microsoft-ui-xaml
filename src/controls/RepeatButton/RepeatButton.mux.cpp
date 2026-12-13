// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/RepeatButton/RepeatButton.mux.h"
#include "runtime/RepeatButtonAutomationPeer/RepeatButtonAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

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
            if (!enabled()) m_pointerId.reset();
            if (!repeating()) stop();
            else if (!m_timer || !m_timer.IsRunning()) schedule(Delay());
        }
        if (&key == &FocusStateDescriptor) update_state(true);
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

    void RepeatButton::OnPointerExited(Input::PointerRoutedEventArgs const& e)
    {
        ButtonBase::OnPointerExited(e);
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
        auto focus = FocusState();
        VisualStateManager::GoToState(self().as<Controls::Control>(),
            !enabled() || focus == Xaml::FocusState::Unfocused ? L"Unfocused" :
            focus == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused", transitions);
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    void RepeatButtonAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Xaml::implementation::UIElement::node(Owner()).invoke();
    }
}
