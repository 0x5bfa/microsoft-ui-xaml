// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SwapChainPanel.mux.g.h"
#include "SwapChainVisual.h"
#include <mutex>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SwapChainPanel : generated::SwapChainPanelT<SwapChainPanel>
    {
        using PointerSource = UI::Input::InputPointerSource;
        using Kinds = UI::Input::InputPointerSourceDeviceKinds;
        static float DefaultCompositionScaleX() { return 1; }
        static float DefaultCompositionScaleY() { return 1; }
        float CompositionScaleX() { return composition_scale().Width; }
        float CompositionScaleY() { return composition_scale().Height; }
        PointerSource CreateCoreIndependentInputSource(Kinds const&);
        ~SwapChainPanel();
        void paint(Surface&, Rect const&, double) override;
        void changing_root(bool) override { drawn = false; }
        void replaced(Property const&, Object const&, Object const&) override;
        int32_t query_interface_tearoff(guid const&, void**) const noexcept override;

    private:
        struct Native final : swapchain::PanelNative2
        {
            explicit Native(SwapChainPanel& value) : owner(value) {}
            SwapChainPanel& owner;
            HRESULT __stdcall QueryInterface(REFIID id, void** result) noexcept override { return owner.QueryInterface(id, result); }
            ULONG __stdcall AddRef() noexcept override { return owner.AddRef(); }
            ULONG __stdcall Release() noexcept override { return owner.Release(); }
            HRESULT __stdcall SetSwapChain(IDXGISwapChain*) noexcept override;
            HRESULT __stdcall SetSwapChainHandle(HANDLE) noexcept override;
        };
        mutable Native native{ *this };
        HRESULT set(IDXGISwapChain*, HANDLE) noexcept;
        Size composition_scale();
        swapchain::Presentation presentation;
        DWORD thread{ GetCurrentThreadId() };
        UI::Dispatching::DispatcherQueue dispatcher{ UI::Dispatching::DispatcherQueue::GetForCurrentThread() };
        std::mutex inputMutex;
        std::atomic<bool> input{};
        bool drawn{};
        Size last{};
    };
}
