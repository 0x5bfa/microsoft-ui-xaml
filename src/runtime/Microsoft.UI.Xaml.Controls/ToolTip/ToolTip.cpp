// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ToolTip/ToolTip.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ToolTipTemplateSettings/ToolTipTemplateSettings.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Primitives::ToolTipTemplateSettings ToolTip::TemplateSettings()
    {
        if (!settings.get()) settings.set(make<Primitives::implementation::ToolTipTemplateSettings>());
        auto data = get_self<Primitives::implementation::ToolTipTemplateSettings>(settings.get());
        data->horizontal = HorizontalOffset();
        data->vertical = VerticalOffset();
        return settings.get();
    }
}
