// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ContainerContentChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ContainerContentChangingEventArgs : mux::runtime::Tracked<ContainerContentChangingEventArgs,
        ContainerContentChangingEventArgsT<ContainerContentChangingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Callback = winrt::Windows::Foundation::TypedEventHandler<Controls::ListViewBase, Controls::ContainerContentChangingEventArgs>;
        Primitives::SelectorItem ItemContainer();
        bool InRecycleQueue() const;
        int32_t ItemIndex() const;
        IInspectable Item();
        uint32_t Phase() const;
        bool Handled() const;
        void Handled(bool value);
        void RegisterUpdateCallback(Callback const& value);
        void RegisterUpdateCallback(uint32_t next, Callback const& value);

        weak_ref<Primitives::SelectorItem> container;
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Callback> callback{ tracking };
        int32_t index{};
        bool recycling{}, setContent{};
    private:
        uint32_t phase{};
        bool handled{};
    };
}
