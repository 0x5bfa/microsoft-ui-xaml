// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.CoreWebView2InitializedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CoreWebView2InitializedEventArgs::CoreWebView2InitializedEventArgs(hresult value) : error(value) {}

    hresult CoreWebView2InitializedEventArgs::Exception() const noexcept { return error; }
}
