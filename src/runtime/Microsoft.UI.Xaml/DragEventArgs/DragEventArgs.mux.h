// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragTypes.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragEventArgs : mux::runtime::drag::Args<DragEventArgsT<DragEventArgs, RoutedEventArgs>>
    {
        using Package = mux::runtime::drag::Package;
        using View = mux::runtime::drag::View;
        using Flags = mux::runtime::drag::Modifiers;
        using Operation = mux::runtime::drag::Result;
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        Package Data() { return data.get(); }
        void Data(Package const& value) { data.set(value); view.set(value ? value.GetView() : nullptr); }
        View DataView() { return view.get(); }
        Xaml::DragUIOverride DragUIOverride() { return visual.get(); }
        Flags Modifiers() { return flags; }
        Operation AcceptedOperation() { return accepted; }
        void AcceptedOperation(Operation value) { accepted = value; }
        Operation AllowedOperations() { return allowed; }
        mux::runtime::tracker_ref<Package> data{ tracking };
        mux::runtime::tracker_ref<View> view{ tracking };
        mux::runtime::tracker_ref<Xaml::DragUIOverride> visual{ tracking };
        Operation allowed{}, accepted{};
        Flags flags{};
        bool handled{};
    };
}
