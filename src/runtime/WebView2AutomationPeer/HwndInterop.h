// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

struct IRawElementProviderSimple;

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct __declspec(uuid("865F5B88-6506-4E64-A4C5-4B7723650731")) IAutomationPeerHwndInterop : ::IUnknown
    {
        virtual HRESULT STDMETHODCALLTYPE GetRawElementProviderSimple(::IRawElementProviderSimple**) noexcept = 0;
        virtual HRESULT STDMETHODCALLTYPE IsCorrectPeerForHwnd(HWND, bool*) noexcept = 0;
    };
}
