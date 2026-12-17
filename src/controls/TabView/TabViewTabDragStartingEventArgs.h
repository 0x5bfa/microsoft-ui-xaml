// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewTabDragStartingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewTabDragStartingEventArgs : mux::runtime::Tracked<TabViewTabDragStartingEventArgs,
        TabViewTabDragStartingEventArgsT<TabViewTabDragStartingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewTabDragStartingEventArgs(Controls::DragItemsStartingEventArgs const& source,
            IInspectable const& value, Controls::TabViewItem const& container);
        IInspectable Item();
        Controls::TabViewItem Tab();
        bool Cancel();
        void Cancel(bool value);
        winrt::Windows::ApplicationModel::DataTransfer::DataPackage Data();
    private:
        mux::runtime::tracker_ref<Controls::DragItemsStartingEventArgs> args{ tracking };
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Controls::TabViewItem> tab{ tracking };
    };
}
