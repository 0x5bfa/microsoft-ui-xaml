// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Hosting.DesktopWindowXamlSourceTakeFocusRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    DesktopWindowXamlSourceTakeFocusRequestedEventArgs::DesktopWindowXamlSourceTakeFocusRequestedEventArgs(Navigation const& value) : request(value) {}

    DesktopWindowXamlSourceTakeFocusRequestedEventArgs::Navigation DesktopWindowXamlSourceTakeFocusRequestedEventArgs::Request() { return request; }
}
