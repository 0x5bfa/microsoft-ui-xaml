// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DragItemsStartingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DragItemsStartingEventArgs : mux::runtime::Tracked<DragItemsStartingEventArgs,
        DragItemsStartingEventArgsT<DragItemsStartingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<IInspectable>;
        using Package = winrt::Windows::ApplicationModel::DataTransfer::DataPackage;
        bool Cancel() const { return canceled; }
        void Cancel(bool value) { canceled = value; }
        List Items() { return items.get(); }
        Package Data() { return data.get(); }

        mux::runtime::tracker_ref<List> items{ tracking };
        mux::runtime::tracker_ref<Package> data{ tracking };
    private:
        bool canceled{};
    };
}
