// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Private.Controls/SliderInteraction/SliderInteraction.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    UI::Xaml::Controls::Orientation SliderInteraction::Orientation()
    {
        return m_orientation;
    }

    void SliderInteraction::Orientation(UI::Xaml::Controls::Orientation const& value)
    {
        const auto orientation = value;
        if (orientation != m_orientation)
        {
            m_orientation = orientation;
            UpdateTransform();

            changes.notify(get_strong().as<Controls::SliderInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"Orientation"));
        }
    }

    double SliderInteraction::Minimum()
    {
        return m_minimum;
    }

    void SliderInteraction::Minimum(double value)
    {

        if (value > m_maximum)
        {
            throw winrt::hresult_invalid_argument(L"Minimum cannot be larger than Maximum.");
        }

        if (value != m_minimum)
        {
            m_minimum = value;
            UpdatePosition(std::max(m_minimum, m_position) - m_position);

            changes.notify(get_strong().as<Controls::SliderInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"Minimum"));
        }
    }

    double SliderInteraction::Maximum()
    {
        return m_maximum;
    }

    void SliderInteraction::Maximum(double value)
    {

        if (value < m_minimum)
        {
            throw winrt::hresult_invalid_argument(L"Maximum cannot be smaller than Minimum.");
        }

        if (value != m_maximum)
        {
            m_maximum = value;
            UpdatePosition(std::min(m_maximum, m_position) - m_position);

            changes.notify(get_strong().as<Controls::SliderInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"Maximum"));
        }
    }

    double SliderInteraction::Position()
    {
        return m_position;
    }

    void SliderInteraction::SmallChange(double value)
    {

        if (value > m_largeChange)
        {
            throw winrt::hresult_invalid_argument(L"SmallChange value cannot be larger than LargeChange value.");
        }

        if (value != m_smallChange)
        {
            m_smallChange = value;
            changes.notify(get_strong().as<Controls::SliderInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"SmallChange"));
        }
    }

    double SliderInteraction::SmallChange()
    {
        return m_smallChange;
    }

    void SliderInteraction::LargeChange(double value)
    {

        if (value < m_smallChange)
        {
            throw winrt::hresult_invalid_argument(L"LargeChange value cannot be smaller than SmallChange value.");
        }

        if (value != m_largeChange)
        {
            m_largeChange = value;
            changes.notify(get_strong().as<Controls::SliderInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"LargeChange"));
        }
    }

    double SliderInteraction::LargeChange()
    {
        return m_largeChange;
    }

    UI::Xaml::implementation::InteractionBase::Events SliderInteraction::GetSupportedEventsCore()
    {
        std::vector<UI::Xaml::RoutedEvent> supportedEvents;

        // Build the list of events that we'll respond to.
        supportedEvents.push_back(UI::Xaml::UIElement::KeyDownEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerMovedEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerPressedEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerReleasedEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerCanceledEvent());
        supportedEvents.push_back(UI::Xaml::UIElement::PointerCaptureLostEvent());

        return winrt::single_threaded_vector(std::move(supportedEvents)).GetView();
    }

    void SliderInteraction::OnKeyDown(UI::Xaml::UIElement const& sender, UI::Xaml::Input::KeyRoutedEventArgs const& args)
    {
        const auto& target = sender;
        const auto& keyArgs = args;

        ConfigureTargetElement(target);

        switch (keyArgs.Key())
        {
        case winrt::Windows::System::VirtualKey::Left:
        case winrt::Windows::System::VirtualKey::Up:
            UpdatePosition(-m_smallChange);
            break;

        case winrt::Windows::System::VirtualKey::Right:
        case winrt::Windows::System::VirtualKey::Down:
            UpdatePosition(m_smallChange);
            break;

        case winrt::Windows::System::VirtualKey::PageUp:
            UpdatePosition(-m_largeChange);
            break;

        case winrt::Windows::System::VirtualKey::PageDown:
            UpdatePosition(m_largeChange);
            break;

        case winrt::Windows::System::VirtualKey::Home:
            UpdatePosition(m_minimum - m_position);
            break;

        case winrt::Windows::System::VirtualKey::End:
            UpdatePosition(m_maximum - m_position);
            break;
        }
    }

    void SliderInteraction::OnPointerMoved(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        if (m_hasPointerCapture)
        {
            const auto& target = sender;
            const auto& pointerArgs = args;
            const auto position = pointerArgs.GetCurrentPoint(target).Position();

            const winrt::Windows::Foundation::Point delta(m_capturePosition.X - position.X, m_capturePosition.Y - position.Y);

            UpdatePosition(m_orientation == UI::Xaml::Controls::Orientation::Horizontal ? -delta.X : -delta.Y);
        }
    }

    void SliderInteraction::OnPointerPressed(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        const auto& target = sender;
        const auto& pointerArgs = args;

        ConfigureTargetElement(target);

        m_hasPointerCapture = target.CapturePointer(pointerArgs.Pointer());
        m_capturePosition = pointerArgs.GetCurrentPoint(target).Position();
    }

    void SliderInteraction::OnPointerReleased(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        const auto& target = sender;
        const auto& pointerArgs = args;

        if (m_hasPointerCapture)
        {
            target.ReleasePointerCapture(pointerArgs.Pointer());
        }
    }

    void SliderInteraction::OnPointerCanceled(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        const auto& target = sender;
        const auto& pointerArgs = args;

        if (m_hasPointerCapture)
        {
            target.ReleasePointerCapture(pointerArgs.Pointer());
        }
    }

    void SliderInteraction::OnPointerCaptureLost(UI::Xaml::UIElement const& sender, UI::Xaml::Input::PointerRoutedEventArgs const& args)
    {
        m_hasPointerCapture = false;
        m_capturePosition = winrt::Windows::Foundation::Point();
    }

    void SliderInteraction::ConfigureTargetElement(const UI::Xaml::UIElement& target)
    {
        if (!m_translateTransform.get())
        {
            UI::Xaml::Media::TranslateTransform translateTransform;

            if (m_orientation == UI::Xaml::Controls::Orientation::Horizontal)
            {
                translateTransform.X(m_position);
                translateTransform.Y(0.0);
            }
            else
            {
                translateTransform.X(0.0);
                translateTransform.Y(m_position);
            }

            target.RenderTransform(translateTransform);

            m_translateTransform.set(translateTransform);
        }
    }

    void SliderInteraction::UpdatePosition(double delta)
    {
        auto position = std::clamp(m_position + delta, m_minimum, m_maximum);
        if (position != m_position)
        {
            m_position = position;

            UpdateTransform();

            changes.notify(get_strong().as<Controls::SliderInteraction>(), UI::Xaml::Data::PropertyChangedEventArgs(L"Position"));
        }
    }

    void SliderInteraction::UpdateTransform()
    {
        if (m_translateTransform.get())
        {
            if (m_orientation == UI::Xaml::Controls::Orientation::Horizontal)
            {
                m_translateTransform.get().X(m_position);
                m_translateTransform.get().Y(0.0);
            }
            else
            {
                m_translateTransform.get().X(0.0);
                m_translateTransform.get().Y(m_position);
            }
        }
    }

    event_token SliderInteraction::PropertyChanged(Notification const& handler) { return changes.add(handler); }

    void SliderInteraction::PropertyChanged(event_token token) noexcept { changes.remove(token); }
}
