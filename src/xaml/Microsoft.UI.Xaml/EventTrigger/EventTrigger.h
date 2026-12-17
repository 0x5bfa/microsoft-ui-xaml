// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EventTrigger.mux.g.h"
#include "xaml/Microsoft.UI.Xaml/TriggerActionCollection/TriggerActionCollection.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct EventTrigger : generated::EventTriggerT<EventTrigger>
    {
        Xaml::RoutedEvent RoutedEvent();
        void RoutedEvent(Xaml::RoutedEvent const& value);
        Xaml::TriggerActionCollection Actions();
        Xaml::RoutedEvent eventId{ nullptr };
        mux::runtime::tracker_ref<Xaml::TriggerActionCollection> actions{ tracking };
    };
}
