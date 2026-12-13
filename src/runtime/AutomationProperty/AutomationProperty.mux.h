// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.AutomationProperty.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    struct AutomationProperty : AutomationPropertyT<AutomationProperty>
    {
        explicit AutomationProperty(int32_t value) : id(value) {}
        int32_t const id;
    };
}
