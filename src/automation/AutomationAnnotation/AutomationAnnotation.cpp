// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.AutomationAnnotation.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    AutomationAnnotation::AutomationAnnotation(Automation::AnnotationType type, Xaml::UIElement const& element )
    {
            Type(type);
            if (element) Element(element);
        }
}
