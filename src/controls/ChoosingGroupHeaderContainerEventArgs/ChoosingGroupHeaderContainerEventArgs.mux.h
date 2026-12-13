// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ChoosingGroupHeaderContainerEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ChoosingGroupHeaderContainerEventArgs : mux::runtime::Tracked<ChoosingGroupHeaderContainerEventArgs,
        ChoosingGroupHeaderContainerEventArgsT<ChoosingGroupHeaderContainerEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Header = Controls::ListViewBaseHeaderItem;
        int32_t GroupIndex() const { return index; }
        IInspectable Group() { return group.get(); }
        Header GroupHeaderContainer() { return container.get(); }
        void GroupHeaderContainer(Header const& value) { container.set(value); }

        int32_t index{};
        mux::runtime::tracker_ref<IInspectable> group{ tracking };
    private:
        mux::runtime::tracker_ref<Header> container{ tracking };
    };
}
