// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewExpandingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewExpandingEventArgs : mux::runtime::Tracked<TreeViewExpandingEventArgs,
        TreeViewExpandingEventArgsT<TreeViewExpandingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit TreeViewExpandingEventArgs(Controls::TreeViewNode const& value) { node.set(value); }
        Controls::TreeViewNode Node() { return node.get(); }
        IInspectable Item() { return Node().Content(); }
    private:
        mux::runtime::tracker_ref<Controls::TreeViewNode> node{ tracking };
    };
}
