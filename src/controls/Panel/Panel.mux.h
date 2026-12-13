// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Panel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Panel : generated::PanelT<Panel>
    {
        Controls::UIElementCollection Children();
        Visuals children() override;
        void paint(Surface&, Rect const&, double) override;
        mux::runtime::tracker_ref<Controls::UIElementCollection> collection{ tracking };
    };
}
