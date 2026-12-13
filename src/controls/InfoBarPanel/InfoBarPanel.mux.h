// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.InfoBarPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct InfoBarPanel : generated::InfoBarPanelT<InfoBarPanel>
    {
        Size MeasureOverride(Size const& availableSize) override;
        Size ArrangeOverride(Size const& finalSize) override;

    private:
        bool m_isVertical{};
    };
}
