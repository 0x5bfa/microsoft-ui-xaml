// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.AutomationProperties.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    Peers::AccessibilityView AutomationProperties::DefaultAccessibilityView() { return Peers::AccessibilityView::Content; }

    Peers::AutomationControlType AutomationProperties::DefaultAutomationControlType() { return Peers::AutomationControlType::Custom; }

    int32_t AutomationProperties::DefaultPositionInSet() { return -1; }

    int32_t AutomationProperties::DefaultSizeOfSet() { return -1; }

    int32_t AutomationProperties::DefaultLevel() { return -1; }

    bool AutomationProperties::DefaultIsDataValidForForm() { return true; }
}
