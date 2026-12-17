// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "EventTrigger.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    Xaml::RoutedEvent EventTrigger::RoutedEvent() { return eventId; }

    void EventTrigger::RoutedEvent(Xaml::RoutedEvent const& value) { eventId = value; }

    Xaml::TriggerActionCollection EventTrigger::Actions()
    {
            if (!actions.get()) actions.set(make<TriggerActionCollection>());
            return actions.get();
        }
}
