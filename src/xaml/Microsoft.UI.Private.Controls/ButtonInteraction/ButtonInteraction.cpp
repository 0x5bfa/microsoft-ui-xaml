// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/ButtonInteraction/ButtonInteraction.h"
#include "xaml/Microsoft.UI.Private.Controls/ButtonInteraction/ButtonInteractionInvokedEventArgs.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    void ButtonInteraction::InvokeMode(Controls::ButtonInteractionInvokeMode const& value)
    {
        const auto invokeMode = value;
        if (invokeMode != m_invokeMode)
        {
            m_invokeMode = value;
            changes.notify(get_strong().as<Controls::ButtonInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"InvokeMode"));
        }
    }

    UI::Xaml::implementation::InteractionBase::Events ButtonInteraction::GetSupportedEventsCore()
    {
        std::vector<UI::Xaml::RoutedEvent> supportedEvents;

        // Build the list of events that we'll respond to.
        supportedEvents.push_back(UI::Xaml::UIElement::KeyDownEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::KeyUpEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerEnteredEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerExitedEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerPressedEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerReleasedEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerCanceledEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerCaptureLostEvent());

        return winrt::single_threaded_vector(std::move(supportedEvents)).GetView();
    }

    void ButtonInteraction::OnKeyDown(UI::Xaml::UIElement const& sender, UI::Xaml::Input::KeyRoutedEventArgs const& args)
    {
        // Only process key events if the pointer is not currently being pressed.
        if (!m_hasPointerCapture)
        {
            auto target = sender;
            auto keyArgs = args;

            switch (keyArgs.Key())
            {
            case winrt::Windows::System::VirtualKey::Space:
            case winrt::Windows::System::VirtualKey::Enter:
                UpdateIsPressing(true);

                if (m_invokeMode == Controls::ButtonInteractionInvokeMode::Press)
                {
                    RaiseInvoked(target);
                }
                break;
            }
        }
    }

    void ButtonInteraction::OnKeyUp(UI::Xaml::UIElement const& sender, UI::Xaml::Input::KeyRoutedEventArgs const& args)
    {
        // Only process key events if the pointer is not currently being pressed.
        if (!m_hasPointerCapture)
        {
            auto target = sender;
            auto keyArgs = args;

            switch (keyArgs.Key())
            {
            case winrt::Windows::System::VirtualKey::Space:
            case winrt::Windows::System::VirtualKey::Enter:
                UpdateIsPressing(false);

                if (m_invokeMode == Controls::ButtonInteractionInvokeMode::Release)
                {
                    RaiseInvoked(target);
                }

                break;
            }
        }
    }

    void ButtonInteraction::OnPointerEntered(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        auto target = sender;
        auto pointerArgs = args;

        UpdateIsHovering(true);

        if (m_invokeMode == Controls::ButtonInteractionInvokeMode::Hover)
        {
            UpdateIsPressing(true);
            RaiseInvoked(target);
        }
    }

    void ButtonInteraction::OnPointerExited(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        auto target = sender;

        UpdateIsHovering(false);

        if (m_invokeMode == Controls::ButtonInteractionInvokeMode::Hover || m_hasPointerCapture)
        {
            UpdateIsPressing(false);
        }
    }

    void ButtonInteraction::OnPointerPressed(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        auto target = sender;
        auto pointerArgs = args;

        UpdateIsPressing(true);

        if (m_invokeMode == Controls::ButtonInteractionInvokeMode::Press)
        {
            RaiseInvoked(target);
        }

        m_hasPointerCapture = target.CapturePointer(pointerArgs.Pointer());
    }

    void ButtonInteraction::OnPointerReleased(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        const auto target = sender;
        const auto pointerArgs = args;

        const bool wasPressing = m_isPressing;

        UpdateIsPressing(false);

        if (wasPressing && m_invokeMode == Controls::ButtonInteractionInvokeMode::Release)
        {
            RaiseInvoked(target);
        }

        if (m_hasPointerCapture)
        {
            target.ReleasePointerCapture(pointerArgs.Pointer());
        }
    }

    void ButtonInteraction::OnPointerCanceled(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        auto target = sender;
        auto pointerArgs = args;

        if (m_hasPointerCapture)
        {
            target.ReleasePointerCapture(pointerArgs.Pointer());
        }

        UpdateIsPressing(false);
    }

    void ButtonInteraction::OnPointerCaptureLost(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        auto target = sender;

        m_hasPointerCapture = false;
        UpdateIsPressing(false);
    }

    void ButtonInteraction::RaiseInvoked(UI::Xaml::UIElement target)
    {
        auto eventArgs = winrt::make_self<ButtonInteractionInvokedEventArgs>(target);
        invoked.notify(get_strong().as<Controls::ButtonInteraction>(), eventArgs.as<Controls::ButtonInteractionInvokedEventArgs>());
    }

    void ButtonInteraction::UpdateIsHovering(bool isHovering)
    {
        if (isHovering != m_isHovering)
        {
            m_isHovering = isHovering;
            changes.notify(get_strong().as<Controls::ButtonInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"IsHovering"));
        }
    }

    void ButtonInteraction::UpdateIsPressing(bool isPressing)
    {
        if (isPressing != m_isPressing)
        {
            m_isPressing = isPressing;
            changes.notify(get_strong().as<Controls::ButtonInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"IsPressing"));
        }
    }

    event_token ButtonInteraction::PropertyChanged(Notification const& handler) { return changes.add(handler); }

    void ButtonInteraction::PropertyChanged(event_token token) noexcept { changes.remove(token); }

    ButtonInteraction::Mode ButtonInteraction::InvokeMode() { return m_invokeMode; }

    bool ButtonInteraction::IsHovering() { return m_isHovering; }

    bool ButtonInteraction::IsPressing() { return m_isPressing; }

    event_token ButtonInteraction::Invoked(InvokedHandler const& handler) { return invoked.add(handler); }

    void ButtonInteraction::Invoked(event_token token) noexcept { invoked.remove(token); }
}
