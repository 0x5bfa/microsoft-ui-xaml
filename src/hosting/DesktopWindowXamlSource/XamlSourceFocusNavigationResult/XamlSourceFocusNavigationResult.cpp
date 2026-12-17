// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Hosting.XamlSourceFocusNavigationResult.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Hosting::implementation
{
    XamlSourceFocusNavigationResult::XamlSourceFocusNavigationResult(bool value) : moved(value) {}

    bool XamlSourceFocusNavigationResult::WasFocusMoved() { return moved; }
}
