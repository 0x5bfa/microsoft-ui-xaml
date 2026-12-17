// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/DragUI/DragTypes.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragEventArgs : mux::runtime::drag::Args<DragEventArgsT<DragEventArgs, RoutedEventArgs>>
    {
        using Package = mux::runtime::drag::Package;
        using View = mux::runtime::drag::View;
        using Flags = mux::runtime::drag::Modifiers;
        using Operation = mux::runtime::drag::Result;
        bool Handled();
        void Handled(bool value);
        Package Data();
        void Data(Package const& value);
        View DataView();
        Xaml::DragUIOverride DragUIOverride();
        Flags Modifiers();
        Operation AcceptedOperation();
        void AcceptedOperation(Operation value);
        Operation AllowedOperations();
        mux::runtime::tracker_ref<Package> data{ tracking };
        mux::runtime::tracker_ref<View> view{ tracking };
        mux::runtime::tracker_ref<Xaml::DragUIOverride> visual{ tracking };
        Operation allowed{}, accepted{};
        Flags flags{};
        bool handled{};
    };
}
