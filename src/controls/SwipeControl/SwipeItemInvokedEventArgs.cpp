// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SwipeItemInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SwipeItemInvokedEventArgs::SwipeItemInvokedEventArgs(Controls::SwipeControl const& owner) { control.set(owner); }

    Controls::SwipeControl SwipeItemInvokedEventArgs::SwipeControl() { return control.get(); }
}
