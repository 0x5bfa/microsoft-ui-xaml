// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CarouselPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CarouselPanel : generated::CarouselPanelT<CarouselPanel>
    {
        bool regular() override { return false; }
        Controls::implementation::ItemLayout::Options options() override;
        void changing_root(bool) override;

    private:
        std::optional<bool> touchOpened;
    };
}
