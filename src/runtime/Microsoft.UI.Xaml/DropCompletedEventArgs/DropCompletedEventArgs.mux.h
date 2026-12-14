// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DropCompletedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/DragUI/DragTypes.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DropCompletedEventArgs : DropCompletedEventArgsT<DropCompletedEventArgs, RoutedEventArgs>
    {
        mux::runtime::drag::Result DropResult() { return result; }
        mux::runtime::drag::Result result{};
    };
}
