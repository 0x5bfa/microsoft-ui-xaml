// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsViewItemInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemsViewItemInvokedEventArgs::ItemsViewItemInvokedEventArgs(Object const& value) { item.set(value); }

    ItemsViewItemInvokedEventArgs::Object ItemsViewItemInvokedEventArgs::InvokedItem() { return item.get(); }
}
