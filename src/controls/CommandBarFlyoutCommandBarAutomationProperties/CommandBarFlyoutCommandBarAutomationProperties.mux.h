// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CommandBarFlyoutCommandBarAutomationProperties.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CommandBarFlyoutCommandBarAutomationProperties
    {
        using Type = Automation::Peers::AutomationControlType;
        static Xaml::DependencyProperty ControlTypeProperty();
        static Type GetControlType(Xaml::UIElement const& element);
        static void SetControlType(Xaml::UIElement const& element, Type const& value);
    };
}
