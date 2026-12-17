// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DropCompletedEventArgs.g.h"
#include "input/DragDrop/DragUI/DragTypes.h"
#include "framework/RoutedEvent/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DropCompletedEventArgs : DropCompletedEventArgsT<DropCompletedEventArgs, RoutedEventArgs>
    {
        mux::runtime::drag::Result DropResult();
        mux::runtime::drag::Result result{};
    };
}
