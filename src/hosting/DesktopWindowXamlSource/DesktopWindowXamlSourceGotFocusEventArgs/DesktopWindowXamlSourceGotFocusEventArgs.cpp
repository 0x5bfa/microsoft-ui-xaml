// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Hosting.DesktopWindowXamlSourceGotFocusEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    DesktopWindowXamlSourceGotFocusEventArgs::DesktopWindowXamlSourceGotFocusEventArgs(Navigation const& value) : request(value) {}

    DesktopWindowXamlSourceGotFocusEventArgs::Navigation DesktopWindowXamlSourceGotFocusEventArgs::Request() { return request; }
}
