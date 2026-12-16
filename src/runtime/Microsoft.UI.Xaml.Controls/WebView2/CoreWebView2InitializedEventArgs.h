// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CoreWebView2InitializedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CoreWebView2InitializedEventArgs : CoreWebView2InitializedEventArgsT<CoreWebView2InitializedEventArgs>
    {
        explicit CoreWebView2InitializedEventArgs(hresult value) : error(value) {}
        hresult Exception() const noexcept { return error; }

    private:
        hresult error;
    };
}
