// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemContainerInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemContainerInvokedEventArgs::ItemContainerInvokedEventArgs(Trigger reason, Object const& value) : trigger(reason) { source.set(value); }

    ItemContainerInvokedEventArgs::Object ItemContainerInvokedEventArgs::OriginalSource() { return source.get(); }

    ItemContainerInvokedEventArgs::Trigger ItemContainerInvokedEventArgs::InteractionTrigger() { return trigger; }

    bool ItemContainerInvokedEventArgs::Handled() { return handled; }

    void ItemContainerInvokedEventArgs::Handled(bool value) { handled = value; }
}
