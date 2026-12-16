// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsPickedEventArgs.mux.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsPickedEventArgs : generated::ItemsPickedEventArgsT<ItemsPickedEventArgs>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<Object>;
        List AddedItems() { return items(added); }
        List RemovedItems() { return items(removed); }
    private:
        List items(mux::runtime::tracker_ref<List>& slot)
        {
            if (!slot.get()) slot.set(make<mux::runtime::ObjectVector<Object>>());
            return slot.get();
        }
        mux::runtime::tracker_ref<List> added{ tracking }, removed{ tracking };
    };
}
