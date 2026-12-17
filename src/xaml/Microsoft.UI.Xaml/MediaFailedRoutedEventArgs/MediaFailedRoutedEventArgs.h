// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "MediaFailedRoutedEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/ExceptionRoutedEventArgs/ExceptionRoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct MediaFailedRoutedEventArgs : MediaFailedRoutedEventArgsT<MediaFailedRoutedEventArgs, Xaml::implementation::ExceptionRoutedEventArgs>
    {
        MediaFailedRoutedEventArgs() = default;
        MediaFailedRoutedEventArgs(hstring const& errorMessage, hstring const& errorTrace, IInspectable const& source = nullptr);

        hstring ErrorTrace() const;

    private:
        hstring trace;
    };
}
