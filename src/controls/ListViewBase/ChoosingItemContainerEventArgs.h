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
        int32_t ItemIndex() const;
        IInspectable Item();
        Row ItemContainer();
        void ItemContainer(Row const& value);
        bool IsContainerPrepared() const;
        void IsContainerPrepared(bool value);

        int32_t index{};
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
    private:
        mux::runtime::tracker_ref<Row> container{ tracking };
        bool prepared{};
    };
}
