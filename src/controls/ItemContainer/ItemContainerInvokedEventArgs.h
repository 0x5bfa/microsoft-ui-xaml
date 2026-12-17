// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemContainerInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemContainerInvokedEventArgs : mux::runtime::Tracked<ItemContainerInvokedEventArgs,
        ItemContainerInvokedEventArgsT<ItemContainerInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        using Trigger = Controls::ItemContainerInteractionTrigger;
        ItemContainerInvokedEventArgs(Trigger reason, Object const& value);
        Object OriginalSource();
        Trigger InteractionTrigger();
        bool Handled();
        void Handled(bool value);
    private:
        mux::runtime::tracker_ref<Object> source{ tracking };
        Trigger trigger;
        bool handled{};
    };
}
