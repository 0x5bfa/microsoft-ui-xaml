// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CleanUpVirtualizedItemEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CleanUpVirtualizedItemEventArgs : CleanUpVirtualizedItemEventArgsT<CleanUpVirtualizedItemEventArgs,
        Xaml::implementation::RoutedEventArgs>
    {
        CleanUpVirtualizedItemEventArgs(IInspectable const& sender, IInspectable const& item, Xaml::UIElement const& element)
        {
            original.set(sender);
            value.set(item);
            visual.set(element);
        }
        IInspectable Value() { return value.get(); }
        Xaml::UIElement UIElement() { return visual.get(); }
        bool Cancel() { return cancel; }
        void Cancel(bool next) { cancel = next; }

    private:
        mux::runtime::tracker_ref<IInspectable> value{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> visual{ tracking };
        bool cancel{};
    };
}
