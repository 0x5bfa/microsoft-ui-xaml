// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewDragItemsCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewDragItemsCompletedEventArgs : mux::runtime::Tracked<TreeViewDragItemsCompletedEventArgs,
        TreeViewDragItemsCompletedEventArgsT<TreeViewDragItemsCompletedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TreeViewDragItemsCompletedEventArgs(Controls::DragItemsCompletedEventArgs const& value, IInspectable const& newParent);
        winrt::Windows::ApplicationModel::DataTransfer::DataPackageOperation DropResult();
        winrt::Windows::Foundation::Collections::IVectorView<IInspectable> Items();
        IInspectable NewParentItem();
    private:
        mux::runtime::tracker_ref<Controls::DragItemsCompletedEventArgs> args{ tracking };
        mux::runtime::tracker_ref<IInspectable> parent{ tracking };
    };
}
