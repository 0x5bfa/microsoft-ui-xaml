// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.WebView2AutomationPeer.mux.g.h"
#include "HwndInterop.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct WebView2AutomationPeer : generated::WebView2AutomationPeerT<WebView2AutomationPeer, IAutomationPeerHwndInterop>
    {
        explicit WebView2AutomationPeer(Controls::WebView2 const& value) { owner = value; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::WebView2>()); }
        Type GetAutomationControlTypeCore() override { return Type::Pane; }
        HRESULT STDMETHODCALLTYPE GetRawElementProviderSimple(::IRawElementProviderSimple**) noexcept override;
        HRESULT STDMETHODCALLTYPE IsCorrectPeerForHwnd(HWND, bool*) noexcept override;
    };
}
