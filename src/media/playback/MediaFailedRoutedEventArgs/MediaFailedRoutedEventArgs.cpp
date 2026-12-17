// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "MediaFailedRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    MediaFailedRoutedEventArgs::MediaFailedRoutedEventArgs(hstring const& errorMessage, hstring const& errorTrace, IInspectable const& source ) : trace(errorTrace)
        {
            message = errorMessage;
            original.set(source);
        }

    hstring MediaFailedRoutedEventArgs::ErrorTrace() const { return trace; }
}
