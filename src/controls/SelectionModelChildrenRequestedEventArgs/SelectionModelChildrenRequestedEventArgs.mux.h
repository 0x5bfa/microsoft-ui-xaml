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
        SelectionModelChildrenRequestedEventArgs(Object const& item, Controls::IndexPath const& index)
        {
            source.set(item);
            path.set(index);
        }
        Object Source()
        {
            if (!active) throw hresult_error(E_FAIL, L"Source is available only during ChildrenRequested.");
            return source.get();
        }
        Controls::IndexPath SourceIndex()
        {
            if (!active) throw hresult_error(E_FAIL, L"SourceIndex is available only during ChildrenRequested.");
            return path.get();
        }
        Object Children() { return children.get(); }
        void Children(Object const& value) { children.set(value); }
        void complete()
        {
            active = false;
            source.set(nullptr);
            path.set(nullptr);
            children.set(nullptr);
        }
    private:
        bool active{ true };
        mux::runtime::tracker_ref<Object> source{ tracking }, children{ tracking };
        mux::runtime::tracker_ref<Controls::IndexPath> path{ tracking };
    };
}
