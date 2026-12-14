// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "Automation.AutomationProperties.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    struct AutomationProperties : generated::AutomationPropertiesT<AutomationProperties>
    {
        static Peers::AccessibilityView DefaultAccessibilityView() { return Peers::AccessibilityView::Content; }
        static Peers::AutomationControlType DefaultAutomationControlType() { return Peers::AutomationControlType::Custom; }
        static int32_t DefaultPositionInSet() { return -1; }
        static int32_t DefaultSizeOfSet() { return -1; }
        static int32_t DefaultLevel() { return -1; }
        static bool DefaultIsDataValidForForm() { return true; }
    };
}
