// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/WinRT/Host.h"
#include <d2d1_1.h>

namespace winrt::Microsoft::UI::Xaml::Printing::implementation
{
    // Capture XAML on its owning thread. Only closed command lists cross to the spooler.
    struct PrintPage
    {
        using Size = mux::runtime::Size;
        PrintPage(Xaml::UIElement const& visual, Size pageSize);

        static com_ptr<ID2D1Device> create_device();
        com_ptr<ID2D1CommandList> record(ID2D1Device* device) const;
        com_ptr<IDXGISurface> preview(com_ptr<ID2D1Device>& device, Size pixels) const;

    private:
        Size m_size;
        mux::runtime::Surface m_frame;
        mux::runtime::Affine m_viewport{ mux::runtime::Affine::Identity() };
    };
}
