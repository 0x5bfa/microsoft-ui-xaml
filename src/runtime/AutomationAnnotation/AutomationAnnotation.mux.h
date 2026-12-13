// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.AutomationAnnotation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    struct AutomationAnnotation : generated::AutomationAnnotationT<AutomationAnnotation>
    {
        AutomationAnnotation() = default;
        explicit AutomationAnnotation(Automation::AnnotationType type, Xaml::UIElement const& element = nullptr)
        {
            Type(type);
            if (element) Element(element);
        }
    };
}
