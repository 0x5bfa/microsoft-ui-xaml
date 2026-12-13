// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Hosting.XamlSourceFocusNavigationResult.g.h"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    struct XamlSourceFocusNavigationResult : XamlSourceFocusNavigationResultT<XamlSourceFocusNavigationResult>
    {
        explicit XamlSourceFocusNavigationResult(bool value) : moved(value) {}
        bool WasFocusMoved() { return moved; }
        bool moved;
    };
}
