// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SwapChainBackgroundPanel.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Grid/Grid.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SwapChainPanel/SwapChainVisual.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SwapChainBackgroundPanel : SwapChainBackgroundPanelT<SwapChainBackgroundPanel, Grid, swapchain::BackgroundNative>
    {
        HRESULT __stdcall SetSwapChain(IDXGISwapChain*) noexcept final;
        void changing_root(bool) override;
        void paint(Surface&, Rect const&, double) override;

    private:
        swapchain::Presentation presentation;
    };
}
