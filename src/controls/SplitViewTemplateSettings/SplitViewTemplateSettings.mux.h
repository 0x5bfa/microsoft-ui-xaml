// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.SplitViewTemplateSettings.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct SplitViewTemplateSettings : SplitViewTemplateSettingsT<SplitViewTemplateSettings, Xaml::implementation::DependencyObject>
    {
        double OpenPaneLength() { return open; }
        double NegativeOpenPaneLength() { return -open; }
        double OpenPaneLengthMinusCompactLength() { return open - compact; }
        double NegativeOpenPaneLengthMinusCompactLength() { return compact - open; }
        Xaml::GridLength OpenPaneGridLength() { return { open, GridUnitType::Pixel }; }
        Xaml::GridLength CompactPaneGridLength() { return { compact, GridUnitType::Pixel }; }
        double open{}, compact{};
    };
}
