// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.ButtonInteraction.g.h"
#include "runtime/Microsoft.UI.Xaml/InteractionBase/InteractionBase.mux.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    // Public SDK metadata derives this private class from DependencyObject.
    struct ButtonInteraction : ButtonInteractionT<ButtonInteraction, UI::Xaml::implementation::DependencyObject,
        UI::Xaml::IInteractionBase, UI::Xaml::IInteractionBaseOverrides>, UI::Xaml::implementation::InteractionHandlers
    {
        Events GetSupportedEventsCore() override;
        void OnKeyDown(UI::Xaml::UIElement const&, UI::Xaml::Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(UI::Xaml::UIElement const&, UI::Xaml::Input::KeyRoutedEventArgs const&) override;
        void OnPointerEntered(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(UI::Xaml::UIElement const&, UI::Xaml::Input::PointerRoutedEventArgs const&) override;
        using Notification = UI::Xaml::Data::PropertyChangedEventHandler;
        event_token PropertyChanged(Notification const& handler) { return changes.add(handler); }
        void PropertyChanged(event_token token) noexcept { changes.remove(token); }
        mux::runtime::CollectionEvent<Notification> changes{ tracking };
        using Mode = Controls::ButtonInteractionInvokeMode;
        Mode InvokeMode() { return m_invokeMode; }
        void InvokeMode(Mode const&);
        bool IsHovering() { return m_isHovering; }
        bool IsPressing() { return m_isPressing; }
        using InvokedHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::ButtonInteraction, Controls::ButtonInteractionInvokedEventArgs>;
        event_token Invoked(InvokedHandler const& handler) { return invoked.add(handler); }
        void Invoked(event_token token) noexcept { invoked.remove(token); }
        mux::runtime::CollectionEvent<InvokedHandler> invoked{ tracking };
        void RaiseInvoked(UI::Xaml::UIElement);
        void UpdateIsHovering(bool);
        void UpdateIsPressing(bool);
        Mode m_invokeMode{ Mode::Release };
        bool m_isHovering{}, m_isPressing{}, m_hasPointerCapture{};
    };
}
