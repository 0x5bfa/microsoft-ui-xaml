// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.mux.h"
#ifdef MUX_PRERELEASE
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/ResizeGripper/ResizeGripper.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ResizeGripperDragCompletedEventArgs/ResizeGripperDragCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ResizeGripperDragDeltaEventArgs/ResizeGripperDragDeltaEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Tabular/SortIndicator/SortIndicator.mux.h"
#endif

#ifdef MUX_PRERELEASE
namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    template<class Args>
    using DragHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::ResizeGripper, Args>;

    void ResizeGripper::BeginDrag()
    {
        if (!IsEnabled() || IsDragging()) return;
        total = 0;
        update(IsDraggingDescriptor, Source::Inherited, box_value(true));
        raise<DragHandler<Object>>(L"Microsoft.UI.Private.Controls.ResizeGripper.DragStarted",
            self().as<Controls::ResizeGripper>(), Object{ nullptr });
    }

    bool ResizeGripper::TryDrag(double distance)
    {
        if (!IsDragging() || !std::isfinite(distance) || std::abs(distance - total) < 0.5) return false;
        auto delta = distance - std::exchange(total, distance);
        raise<DragHandler<Controls::ResizeGripperDragDeltaEventArgs>>(L"Microsoft.UI.Private.Controls.ResizeGripper.DragDelta",
            self().as<Controls::ResizeGripper>(), make<ResizeGripperDragDeltaEventArgs>(delta, distance));
        return true;
    }

    void ResizeGripper::EndDrag(bool canceled)
    {
        if (!IsDragging()) return;
        auto distance = total;
        pointer = 0;
        update(IsDraggingDescriptor, Source::Inherited, box_value(false));
        ReleasePointerCaptures();
        raise<DragHandler<Controls::ResizeGripperDragCompletedEventArgs>>(L"Microsoft.UI.Private.Controls.ResizeGripper.DragCompleted",
            self().as<Controls::ResizeGripper>(), make<ResizeGripperDragCompletedEventArgs>(distance, canceled));
    }

    bool ResizeGripper::TryKeyboardStep(winrt::Windows::System::VirtualKey key)
    {
        using mux::runtime::Key;
        if (!IsEnabled()) return false;
        double direction{};
        if (horizontal())
        {
            if (key == Key::Left) direction = -1;
            else if (key == Key::Right) direction = 1;
            if (FlowDirection() == Xaml::FlowDirection::RightToLeft) direction = -direction;
        }
        else if (key == Key::Up) direction = -1;
        else if (key == Key::Down) direction = 1;
        if (!direction) return false;
        if (IsDragging()) return true;
        auto increment = KeyboardIncrement();
        if (!std::isfinite(increment) || increment <= 0) increment = DefaultKeyboardIncrement();
        if (GetKeyState(VK_SHIFT) & 0x8000) direction *= 4;
        try
        {
            BeginDrag();
            TryDrag(direction * std::max(0.5, increment));
        }
        catch (...) { EndDrag(true); throw; }
        EndDrag(false);
        return true;
    }

    void ResizeGripper::OnKeyDown(Xaml::Input::KeyRoutedEventArgs const& args)
    {
        if (args.Key() == mux::runtime::Key::Escape && IsDragging())
        {
            EndDrag(true);
            args.Handled(true);
        }
        else if (TryKeyboardStep(args.Key())) args.Handled(true);
    }

    double ResizeGripper::coordinate(PointerArgs const& args)
    {
        auto point = args.GetCurrentPoint(ManipulationContainer()).Position();
        if (!horizontal()) return point.Y;
        return FlowDirection() == Xaml::FlowDirection::RightToLeft ? -point.X : point.X;
    }

    void ResizeGripper::OnPointerPressed(PointerArgs const& args)
    {
        if (IsDragging() || !IsEnabled() || !CapturePointer(args.Pointer())) return;
        pointer = args.Pointer().PointerId();
        start = coordinate(args);
        args.Handled(true);
        Focus(Xaml::FocusState::Pointer);
        BeginDrag();
    }

    void ResizeGripper::OnPointerMoved(PointerArgs const& args)
    {
        if (!IsDragging() || pointer != args.Pointer().PointerId()) return;
        TryDrag(coordinate(args) - start);
        args.Handled(true);
    }

    void ResizeGripper::OnPointerReleased(PointerArgs const& args)
    {
        if (!IsDragging() || pointer != args.Pointer().PointerId()) return;
        TryDrag(coordinate(args) - start);
        EndDrag(false);
        args.Handled(true);
    }

    ResizeGripper::Peer ResizeGripper::OnCreateAutomationPeer()
    {
        return Controls::ResizeGripperAutomationPeer(self().as<Controls::ResizeGripper>());
    }

    SortIndicator::Visual SortIndicator::default_content()
    {
        if (Direction() == SortIndicatorDirection::None) return nullptr;
        Xaml::Controls::TextBlock glyph;
        glyph.Text(Direction() == SortIndicatorDirection::Ascending ? L"\u2191" : L"\u2193");
        return glyph;
    }

    void SortIndicator::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &DirectionDescriptor && applied && !Template()) template_child(default_content());
    }

    SortIndicator::Peer SortIndicator::OnCreateAutomationPeer()
    {
        return Controls::SortIndicatorAutomationPeer(self().as<Controls::SortIndicator>());
    }
}
#endif
