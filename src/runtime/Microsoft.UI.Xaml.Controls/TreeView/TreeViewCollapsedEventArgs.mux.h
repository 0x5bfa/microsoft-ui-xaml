// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewCollapsedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewCollapsedEventArgs : mux::runtime::Tracked<TreeViewCollapsedEventArgs,
        TreeViewCollapsedEventArgsT<TreeViewCollapsedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit TreeViewCollapsedEventArgs(Controls::TreeViewNode const& value) { node.set(value); }
        Controls::TreeViewNode Node() { return node.get(); }
        IInspectable Item() { return Node().Content(); }
    private:
        mux::runtime::tracker_ref<Controls::TreeViewNode> node{ tracking };
    };
}
