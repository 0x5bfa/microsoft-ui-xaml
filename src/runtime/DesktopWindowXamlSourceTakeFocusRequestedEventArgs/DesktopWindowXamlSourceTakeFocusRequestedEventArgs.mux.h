// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.DesktopWindowXamlSourceTakeFocusRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct DesktopWindowXamlSourceTakeFocusRequestedEventArgs : DesktopWindowXamlSourceTakeFocusRequestedEventArgsT<DesktopWindowXamlSourceTakeFocusRequestedEventArgs>
    {
        using Navigation = Hosting::XamlSourceFocusNavigationRequest;
        explicit DesktopWindowXamlSourceTakeFocusRequestedEventArgs(Navigation const& value) : request(value) {}
        Navigation Request() { return request; }
        Navigation request;
    };
}
