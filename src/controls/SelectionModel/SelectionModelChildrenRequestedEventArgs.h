// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SelectionModelChildrenRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SelectionModelChildrenRequestedEventArgs : mux::runtime::Tracked<SelectionModelChildrenRequestedEventArgs,
        SelectionModelChildrenRequestedEventArgsT<SelectionModelChildrenRequestedEventArgs,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Object = winrt::Windows::Foundation::IInspectable;
        SelectionModelChildrenRequestedEventArgs(Object const& item, Controls::IndexPath const& index);
        Object Source();
        Controls::IndexPath SourceIndex();
        Object Children();
        void Children(Object const& value);
        void complete();
    private:
        bool active{ true };
        mux::runtime::tracker_ref<Object> source{ tracking }, children{ tracking };
        mux::runtime::tracker_ref<Controls::IndexPath> path{ tracking };
    };
}
