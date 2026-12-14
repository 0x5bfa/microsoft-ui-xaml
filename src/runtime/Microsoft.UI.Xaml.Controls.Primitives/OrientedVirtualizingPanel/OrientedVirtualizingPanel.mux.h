// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.OrientedVirtualizingPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct OrientedVirtualizingPanel : generated::OrientedVirtualizingPanelT<OrientedVirtualizingPanel>
    {
        void GetInsertionIndexes(winrt::Windows::Foundation::Point const&, int32_t& first, int32_t& second);
    };
}
