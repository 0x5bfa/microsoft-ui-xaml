// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.mux.h"

#include "Controls.Primitives.ToolTipTemplateSettings.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ToolTipTemplateSettings : ToolTipTemplateSettingsT<ToolTipTemplateSettings, Xaml::implementation::DependencyObject>
    {
        double FromHorizontalOffset() { return horizontal; }
        double FromVerticalOffset() { return vertical; }
        double horizontal{}, vertical{};
    };
}
