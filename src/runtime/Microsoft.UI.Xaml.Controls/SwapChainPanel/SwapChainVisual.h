// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <dxgi1_2.h>
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::swapchain
{
    // ABI declarations from microsoft.ui.xaml.media.dxinterop.idl.
    struct __declspec(uuid("24d43d84-4246-4aa7-9774-8604cb73d90d")) BackgroundNative : ::IUnknown
    {
        virtual HRESULT __stdcall SetSwapChain(IDXGISwapChain*) = 0;
    };

    struct __declspec(uuid("63aad0b8-7c24-40ff-85a8-640d944cc325")) PanelNative : ::IUnknown
    {
        virtual HRESULT __stdcall SetSwapChain(IDXGISwapChain*) = 0;
    };

    struct __declspec(uuid("88fd8248-10da-4810-bb4c-010dd27faea9")) PanelNative2 : PanelNative
    {
        virtual HRESULT __stdcall SetSwapChainHandle(HANDLE) = 0;
    };

    struct Presentation
    {
        Presentation();
        void set(IDXGISwapChain*, HANDLE, bool background);
        void paint(mux::runtime::Surface&, mux::runtime::Rect const&, bool hitTarget);
        UI::Composition::SpriteVisual sprite{ nullptr };
        UI::Composition::CompositionSurfaceBrush brush{ nullptr };
    };
}
