// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ToolTip.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ToolTip : generated::ToolTipT<ToolTip>
    {
        Primitives::ToolTipTemplateSettings TemplateSettings();
        mux::runtime::tracker_ref<Primitives::ToolTipTemplateSettings> settings{ tracking };
    };
}
