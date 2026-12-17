// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.AccessKeyInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    bool AccessKeyInvokedEventArgs::Handled() { return handled; }

    void AccessKeyInvokedEventArgs::Handled(bool value) { handled = value; }
}
