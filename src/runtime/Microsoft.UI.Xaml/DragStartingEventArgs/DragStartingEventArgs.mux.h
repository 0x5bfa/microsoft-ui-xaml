// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragStartingEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragTypes.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragStartingEventArgs : mux::runtime::drag::Args<DragStartingEventArgsT<DragStartingEventArgs, RoutedEventArgs>>
    {
        using Package = mux::runtime::drag::Package;
        using Operation = mux::runtime::drag::Result;
        bool Cancel() { return cancel; }
        void Cancel(bool value) { cancel = value; }
        Package Data() { return data.get(); }
        Xaml::DragUI DragUI() { return visual.get(); }
        Operation AllowedOperations() { return allowed; }
        void AllowedOperations(Operation value) { allowed = value; }
        mux::runtime::tracker_ref<Package> data{ tracking };
        mux::runtime::tracker_ref<Xaml::DragUI> visual{ tracking };
        Operation allowed{ Operation::Copy | Operation::Move | Operation::Link };
        bool cancel{};
    };
}
