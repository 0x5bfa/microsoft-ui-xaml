// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

#include "SizeChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SizeChangedEventArgs : SizeChangedEventArgsT<SizeChangedEventArgs, RoutedEventArgs>
    {
        using Size = winrt::Windows::Foundation::Size;
        SizeChangedEventArgs(Size before, Size after) : previous(before), next(after) {}
        Size PreviousSize() { return previous; }
        Size NewSize() { return next; }
        Size previous, next;
    };
}
