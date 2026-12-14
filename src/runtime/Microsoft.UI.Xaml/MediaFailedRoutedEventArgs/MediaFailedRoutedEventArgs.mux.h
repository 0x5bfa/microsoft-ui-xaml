// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "MediaFailedRoutedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/ExceptionRoutedEventArgs/ExceptionRoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct MediaFailedRoutedEventArgs : MediaFailedRoutedEventArgsT<MediaFailedRoutedEventArgs, Xaml::implementation::ExceptionRoutedEventArgs>
    {
        MediaFailedRoutedEventArgs() = default;
        MediaFailedRoutedEventArgs(hstring const& errorMessage, hstring const& errorTrace, IInspectable const& source = nullptr)
            : trace(errorTrace)
        {
            message = errorMessage;
            original.set(source);
        }

        hstring ErrorTrace() const { return trace; }

    private:
        hstring trace;
    };
}
