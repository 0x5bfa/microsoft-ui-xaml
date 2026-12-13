// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewDragItemsStartingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewDragItemsStartingEventArgs : mux::runtime::Tracked<TreeViewDragItemsStartingEventArgs,
        TreeViewDragItemsStartingEventArgsT<TreeViewDragItemsStartingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit TreeViewDragItemsStartingEventArgs(Controls::DragItemsStartingEventArgs const& value) { args.set(value); }
        bool Cancel() { return args.get().Cancel(); }
        void Cancel(bool value) { args.get().Cancel(value); }
        auto Data() { return args.get().Data(); }
        auto Items() { return args.get().Items(); }
    private:
        mux::runtime::tracker_ref<Controls::DragItemsStartingEventArgs> args{ tracking };
    };
}
