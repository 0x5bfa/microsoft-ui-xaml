// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "Automation.AutomationProperties.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    struct AutomationProperties : generated::AutomationPropertiesT<AutomationProperties>
    {
        static Peers::AccessibilityView DefaultAccessibilityView();
        static Peers::AutomationControlType DefaultAutomationControlType();
        static int32_t DefaultPositionInSet();
        static int32_t DefaultSizeOfSet();
        static int32_t DefaultLevel();
        static bool DefaultIsDataValidForForm();
    };
}
