// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SwapChainBackgroundPanel/SwapChainBackgroundPanel.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    HRESULT __stdcall SwapChainBackgroundPanel::SetSwapChain(IDXGISwapChain* chain) noexcept try
    {
        tracking.check_thread();
        presentation.set(chain, nullptr, true);
        InvalidateMeasure();
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    void SwapChainBackgroundPanel::changing_root(bool entering)
    {
        if (!entering) return;
        auto parent = visual_parent();
        if (parent && (!parent.try_as<Controls::Page>() || node(parent).visual_parent()))
            throw hresult_error(E_FAIL, L"SwapChainBackgroundPanel must be the root visual or the child of a root Page.");
    }

    void SwapChainBackgroundPanel::paint(Surface& target, Rect const& rect, double opacity)
    {
        presentation.paint(target, rect, false);
        Grid::paint(target, rect, opacity);
    }
}
