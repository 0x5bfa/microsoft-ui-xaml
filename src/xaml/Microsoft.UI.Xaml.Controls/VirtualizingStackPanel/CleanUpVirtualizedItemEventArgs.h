// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CleanUpVirtualizedItemEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CleanUpVirtualizedItemEventArgs : CleanUpVirtualizedItemEventArgsT<CleanUpVirtualizedItemEventArgs,
        Xaml::implementation::RoutedEventArgs>
    {
        CleanUpVirtualizedItemEventArgs(IInspectable const& sender, IInspectable const& item, Xaml::UIElement const& element);
        IInspectable Value();
        Xaml::UIElement UIElement();
        bool Cancel();
        void Cancel(bool next);

    private:
        mux::runtime::tracker_ref<IInspectable> value{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> visual{ tracking };
        bool cancel{};
    };
}
