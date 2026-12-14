// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.ContextRequestedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/TappedRoutedEventArgs/GestureArgs.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ContextRequestedEventArgs : GestureArgs<ContextRequestedEventArgsT<ContextRequestedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        bool TryGetPosition(Xaml::UIElement const& relativeTo, winrt::Windows::Foundation::Point& result)
        {
            result = positioned ? GetPosition(relativeTo) : winrt::Windows::Foundation::Point{};
            return positioned;
        }
        bool positioned{};
    };
}
