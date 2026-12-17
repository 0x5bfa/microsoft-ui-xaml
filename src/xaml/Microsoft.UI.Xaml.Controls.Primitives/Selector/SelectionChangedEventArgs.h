// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectionChangedEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SelectionChangedEventArgs : SelectionChangedEventArgsT<SelectionChangedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<IInspectable>;
        SelectionChangedEventArgs(List const& removedItems, List const& addedItems);
        List RemovedItems();
        List AddedItems();

        static Controls::SelectionChangedEventArgs create(IInspectable const& sender, IInspectable const& old, IInspectable const& value);
    private:
        mux::runtime::tracker_ref<List> removed{ tracking }, added{ tracking };
    };
}
