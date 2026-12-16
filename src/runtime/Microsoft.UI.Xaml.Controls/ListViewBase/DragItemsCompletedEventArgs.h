// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DragItemsCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DragItemsCompletedEventArgs : mux::runtime::Tracked<DragItemsCompletedEventArgs,
        DragItemsCompletedEventArgsT<DragItemsCompletedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using View = winrt::Windows::Foundation::Collections::IVectorView<IInspectable>;
        using Operation = winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation;
        DragItemsCompletedEventArgs(View const& values, Operation operation) : result(operation) { items.set(values); }
        View Items() { return items.get(); }
        Operation DropResult() const { return result; }
    private:
        mux::runtime::tracker_ref<View> items{ tracking };
        Operation const result;
    };
}
