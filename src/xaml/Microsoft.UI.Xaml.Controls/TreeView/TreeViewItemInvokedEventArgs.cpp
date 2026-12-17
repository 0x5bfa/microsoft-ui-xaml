// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TreeViewItemInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewItemInvokedEventArgs::TreeViewItemInvokedEventArgs(IInspectable const& value) { item.set(value); }

    winrt::Windows::Foundation::IInspectable TreeViewItemInvokedEventArgs::InvokedItem() { return item.get(); }

    bool TreeViewItemInvokedEventArgs::Handled() const { return handled; }

    void TreeViewItemInvokedEventArgs::Handled(bool value) { handled = value; }
}
