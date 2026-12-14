// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EventTrigger.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/TriggerActionCollection/TriggerActionCollection.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct EventTrigger : generated::EventTriggerT<EventTrigger>
    {
        Xaml::RoutedEvent RoutedEvent() { return eventId; }
        void RoutedEvent(Xaml::RoutedEvent const& value) { eventId = value; }
        Xaml::TriggerActionCollection Actions()
        {
            if (!actions.get()) actions.set(make<TriggerActionCollection>());
            return actions.get();
        }
        Xaml::RoutedEvent eventId{ nullptr };
        mux::runtime::tracker_ref<Xaml::TriggerActionCollection> actions{ tracking };
    };
}
