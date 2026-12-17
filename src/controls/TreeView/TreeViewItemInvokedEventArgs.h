// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewItemInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewItemInvokedEventArgs : mux::runtime::Tracked<TreeViewItemInvokedEventArgs,
        TreeViewItemInvokedEventArgsT<TreeViewItemInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit TreeViewItemInvokedEventArgs(IInspectable const& value);
        IInspectable InvokedItem();
        bool Handled() const;
        void Handled(bool value);
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        bool handled{};
    };
}
