// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    UIElement::InteractionVector UIElement::Interactions()
    {
        tracking.check_thread();
        if (!interactions.get()) interactions.set(make<mux::runtime::ObjectVector<Xaml::InteractionBase>>());
        return interactions.get();
    }

    UIElement::InteractionList UIElement::interaction_handlers(Xaml::RoutedEvent const& id)
    {
        // A supported event is delivered to the whole collection instead of
        // the regular class and instance handlers. Pin the route for reentry.
        if (auto list = interactions.get())
        {
            auto snapshot = list.GetView();
            for (auto const& item : snapshot)
            {
                uint32_t index{};
                if (auto events = item.GetSupportedEvents(); events && events.IndexOf(id, index)) return snapshot;
            }
        }
        return nullptr;
    }
}
