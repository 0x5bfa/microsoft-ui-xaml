// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.DesktopWindowXamlSourceGotFocusEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct DesktopWindowXamlSourceGotFocusEventArgs : DesktopWindowXamlSourceGotFocusEventArgsT<DesktopWindowXamlSourceGotFocusEventArgs>
    {
        using Navigation = Hosting::XamlSourceFocusNavigationRequest;
        explicit DesktopWindowXamlSourceGotFocusEventArgs(Navigation const& value);
        Navigation Request();
        Navigation request;
    };
}
