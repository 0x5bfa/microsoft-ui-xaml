// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "InteractionBase.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct InteractionHandlers
    {
        using Events = winrt::Windows::Foundation::Collections::IVectorView<Xaml::RoutedEvent>;
        Events GetSupportedEvents() { return GetSupportedEventsCore(); }
        virtual Events GetSupportedEventsCore() { return nullptr; }
        virtual void OnKeyDown(Xaml::UIElement const&, Input::KeyRoutedEventArgs const&) {}
        virtual void OnKeyUp(Xaml::UIElement const&, Input::KeyRoutedEventArgs const&) {}
        virtual void OnPointerEntered(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerExited(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerMoved(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerPressed(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerReleased(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerCaptureLost(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerCanceled(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnPointerWheelChanged(Xaml::UIElement const&, Input::PointerRoutedEventArgs const&) {}
        virtual void OnTapped(Xaml::UIElement const&, Input::TappedRoutedEventArgs const&) {}
        virtual void OnDoubleTapped(Xaml::UIElement const&, Input::DoubleTappedRoutedEventArgs const&) {}
        virtual void OnHolding(Xaml::UIElement const&, Input::HoldingRoutedEventArgs const&) {}
        virtual void OnRightTapped(Xaml::UIElement const&, Input::RightTappedRoutedEventArgs const&) {}
        virtual void OnDragEnter(Xaml::UIElement const&, Xaml::DragEventArgs const&) {}
        virtual void OnDragLeave(Xaml::UIElement const&, Xaml::DragEventArgs const&) {}
        virtual void OnDragOver(Xaml::UIElement const&, Xaml::DragEventArgs const&) {}
        virtual void OnDrop(Xaml::UIElement const&, Xaml::DragEventArgs const&) {}
    };

    struct InteractionBase : mux::runtime::Tracked<InteractionBase, InteractionBaseT<InteractionBase, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>, InteractionHandlers
    {
        Events GetSupportedEvents() { return overridable().GetSupportedEventsCore(); }
    };
}
