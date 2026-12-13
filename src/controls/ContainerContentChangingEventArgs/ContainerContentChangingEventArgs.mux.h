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
        Primitives::SelectorItem ItemContainer() { return container.get(); }
        bool InRecycleQueue() const { return recycling; }
        int32_t ItemIndex() const { return index; }
        IInspectable Item() { return item.get(); }
        uint32_t Phase() const { return phase; }
        bool Handled() const { return handled; }
        void Handled(bool value) { handled = value; }
        void RegisterUpdateCallback(Callback const& value) { RegisterUpdateCallback(phase + 1, value); }
        void RegisterUpdateCallback(uint32_t next, Callback const& value)
        {
            phase = next;
            callback.set(value);
        }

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
