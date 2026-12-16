// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectionChangedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SelectionChangedEventArgs : SelectionChangedEventArgsT<SelectionChangedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<IInspectable>;
        SelectionChangedEventArgs(List const& removedItems, List const& addedItems)
        {
            if (!removedItems || !addedItems) throw hresult_invalid_argument();
            removed.set(removedItems);
            added.set(addedItems);
        }
        List RemovedItems() { return removed.get(); }
        List AddedItems() { return added.get(); }

        static Controls::SelectionChangedEventArgs create(IInspectable const& sender, IInspectable const& old, IInspectable const& value)
        {
            auto from = make<mux::runtime::ObjectVector<IInspectable>>();
            auto to = make<mux::runtime::ObjectVector<IInspectable>>();
            if (old) from.Append(old);
            if (value) to.Append(value);
            auto args = make_self<SelectionChangedEventArgs>(from, to);
            args->original.set(sender);
            return args.as<Controls::SelectionChangedEventArgs>();
        }
    private:
        mux::runtime::tracker_ref<List> removed{ tracking }, added{ tracking };
    };
}
