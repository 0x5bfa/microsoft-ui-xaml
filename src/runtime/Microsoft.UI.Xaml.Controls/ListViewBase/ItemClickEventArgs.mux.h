// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "Controls.ItemClickEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemClickEventArgs : ItemClickEventArgsT<ItemClickEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        IInspectable ClickedItem() { return clicked.get(); }
        mux::runtime::tracker_ref<IInspectable> clicked{ tracking };
    };
}
