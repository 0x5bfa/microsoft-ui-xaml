// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

#include "SizeChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SizeChangedEventArgs : SizeChangedEventArgsT<SizeChangedEventArgs, RoutedEventArgs>
    {
        using Size = winrt::Windows::Foundation::Size;
        SizeChangedEventArgs(Size before, Size after);
        Size PreviousSize();
        Size NewSize();
        Size previous, next;
    };
}
