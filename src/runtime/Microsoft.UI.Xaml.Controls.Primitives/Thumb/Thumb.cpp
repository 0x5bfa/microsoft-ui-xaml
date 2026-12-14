// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Thumb/Thumb.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ThumbAutomationPeer/ThumbAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/DragStartedEventArgs/DragStartedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/DragDeltaEventArgs/DragDeltaEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/DragCompletedEventArgs/DragCompletedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    Thumb::Thumb()
    {
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
    }

    Thumb::Peer Thumb::OnCreateAutomationPeer()
    {
        return Automation::Peers::ThumbAutomationPeer(self().as<Primitives::Thumb>());
    }

    Thumb::Point Thumb::position(Input::PointerRoutedEventArgs const& e)
    {
        auto point = e.GetCurrentPoint(nullptr).Position();
        auto local = m_toParent.TransformPoint({ point.X, point.Y });
        return { local.x, local.y };
    }

    void Thumb::OnPointerPressed(Input::PointerRoutedEventArgs const& e)
    {
        if (e.Handled() || m_pointerId || !enabled() || !e.GetCurrentPoint(nullptr).Properties().IsLeftButtonPressed()) return;
        auto parent = visual_parent();
        if (!parent) return;

        // A thumb can move during DragDelta. Keep the original coordinate system for the entire drag.
        m_toParent = node(parent).world_transform();
        if (!m_toParent.Invert() || !CapturePointer(e.Pointer())) return;
        e.Handled(true);
        m_pointerId = e.Pointer().PointerId();
        m_origin = m_previous = position(e);
        try
        {
            auto mode = ManipulationMode();
            if (e.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Pen &&
                (mode & Input::ManipulationModes::System) == Input::ManipulationModes::System)
            {
                ManipulationMode(mode & ~Input::ManipulationModes::System);
                m_prePenMode = mode;
            }
            update(IsDraggingDescriptor, Source::Inherited, box_value(true));
            if (!m_pointerId) return;
            auto args = make_self<DragStartedEventArgs>(m_origin.X, m_origin.Y);
            args->original.set(self());
            raise<Primitives::DragStartedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.Thumb.DragStarted",
                self(), args.as<Primitives::DragStartedEventArgs>());
        }
        catch (...)
        {
            CancelDrag();
            throw;
        }
    }

    void Thumb::OnPointerMoved(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointerId != e.Pointer().PointerId()) return;
        auto next = position(e);
        if (next.X == m_previous.X && next.Y == m_previous.Y) return;
        auto args = make_self<DragDeltaEventArgs>(next.X - m_previous.X, next.Y - m_previous.Y);
        args->original.set(self());
        m_previous = next;
        raise<Primitives::DragDeltaEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.Thumb.DragDelta",
            self(), args.as<Primitives::DragDeltaEventArgs>());
    }

    void Thumb::finish(bool canceled)
    {
        if (!m_pointerId) return;
        m_pointerId.reset();
        auto args = make_self<DragCompletedEventArgs>(m_previous.X - m_origin.X, m_previous.Y - m_origin.Y, canceled);
        args->original.set(self());
        if (auto mode = std::exchange(m_prePenMode, std::nullopt)) ManipulationMode(*mode);
        update(IsDraggingDescriptor, Source::Inherited, box_value(false));
        if (!m_pointerId) ReleasePointerCaptures();
        raise<Primitives::DragCompletedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.Thumb.DragCompleted",
            self(), args.as<Primitives::DragCompletedEventArgs>());
    }

    void Thumb::CancelDrag() { finish(true); }

    void Thumb::OnPointerReleased(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointerId == e.Pointer().PointerId()) finish(false);
    }

    void Thumb::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointerId == e.Pointer().PointerId()) finish(false);
    }

    void Thumb::OnPointerCanceled(Input::PointerRoutedEventArgs const& e)
    {
        if (m_pointerId == e.Pointer().PointerId()) finish(true);
    }

    void Thumb::OnPointerEntered(Input::PointerRoutedEventArgs const&)
    {
        m_over = enabled();
        update_state(true);
    }

    void Thumb::OnPointerExited(Input::PointerRoutedEventArgs const&)
    {
        m_over = false;
        update_state(true);
    }

    void Thumb::changing_root(bool live)
    {
        if (!live) { m_over = false; finish(false); }
        Control::changing_root(live);
    }

    void Thumb::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ManipulationModeDescriptor) m_prePenMode.reset();
        if (&key == &VisibilityDescriptor || &key == &IsEnabledDescriptor)
        {
            if (!enabled() || Visibility() != Xaml::Visibility::Visible) m_over = false;
            if (!enabled()) finish(false);
        }
        if (&key == &IsDraggingDescriptor || &key == &IsEnabledDescriptor ||
            &key == &FocusStateDescriptor || &key == &VisibilityDescriptor || &key == &ActualThemeDescriptor) update_state(true);
    }

    void Thumb::update_state(bool transitions)
    {
        if (!applied) return;
        if (!Template())
        {
            Controls::implementation::ProgressBrushes brushes(*this);
            hstring suffix = IsDragging() ? L"Pressed" : m_over ? L"PointerOver" : L"";
            auto alpha = static_cast<uint8_t>(IsDragging() ? 153 : m_over ? 102 : 51);
            brushes.set(BackgroundDescriptor, L"ThumbBackground" + suffix,
                { alpha, 0, 0, 0 }, { alpha, 255, 255, 255 });
            brushes.set(BorderBrushDescriptor, L"ThumbBorderBrush" + suffix, {}, {});
            return;
        }
        auto control = self().as<Controls::Control>();
        auto state = !enabled() ? L"Disabled" : IsDragging() ? L"Pressed" : m_over ? L"PointerOver" : L"Normal";
        VisualStateManager::GoToState(control, state, transitions);
        VisualStateManager::GoToState(control, enabled() && FocusState() != Xaml::FocusState::Unfocused ?
            L"Focused" : L"Unfocused", transitions);
    }
}
