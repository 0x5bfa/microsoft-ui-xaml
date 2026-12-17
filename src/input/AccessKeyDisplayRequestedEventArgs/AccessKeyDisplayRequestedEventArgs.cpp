// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.AccessKeyDisplayRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    AccessKeyDisplayRequestedEventArgs::AccessKeyDisplayRequestedEventArgs(hstring const& text) : keys(text) {}

    hstring AccessKeyDisplayRequestedEventArgs::PressedKeys() { return keys; }
}
