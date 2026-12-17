// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ChoosingItemContainerEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ChoosingItemContainerEventArgs : mux::runtime::Tracked<ChoosingItemContainerEventArgs,
        ChoosingItemContainerEventArgsT<ChoosingItemContainerEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Row = Primitives::SelectorItem;
        int32_t ItemIndex() const { return index; }
        IInspectable Item() { return item.get(); }
        Row ItemContainer() { return container.get(); }
        void ItemContainer(Row const& value) { container.set(value); }
        bool IsContainerPrepared() const { return prepared; }
        void IsContainerPrepared(bool value) { prepared = value; }

        int32_t index{};
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
    private:
        mux::runtime::tracker_ref<Row> container{ tracking };
        bool prepared{};
    };
}
