// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsViewItemInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsViewItemInvokedEventArgs : mux::runtime::Tracked<ItemsViewItemInvokedEventArgs,
        ItemsViewItemInvokedEventArgsT<ItemsViewItemInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        explicit ItemsViewItemInvokedEventArgs(Object const& value) { item.set(value); }
        Object InvokedItem() { return item.get(); }
    private:
        mux::runtime::tracker_ref<Object> item{ tracking };
    };
}
