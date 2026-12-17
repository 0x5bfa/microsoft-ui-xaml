// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "RoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    winrt::Windows::Foundation::IInspectable RoutedEventArgs::OriginalSource() { return original.get(); }
}
