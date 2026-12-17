// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsPickedEventArgs.mux.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsPickedEventArgs : generated::ItemsPickedEventArgsT<ItemsPickedEventArgs>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<Object>;
        List AddedItems();
        List RemovedItems();
    private:
        List items(mux::runtime::tracker_ref<List>& slot);
        mux::runtime::tracker_ref<List> added{ tracking }, removed{ tracking };
    };
}
