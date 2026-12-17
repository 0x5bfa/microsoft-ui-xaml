// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.AutomationElementIdentifiers.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::implementation
{
    struct AutomationElementIdentifiers : AutomationElementIdentifiersT<AutomationElementIdentifiers>
    {
        static Automation::AutomationProperty AcceleratorKeyProperty();
        static Automation::AutomationProperty AccessKeyProperty();
        static Automation::AutomationProperty AutomationIdProperty();
        static Automation::AutomationProperty BoundingRectangleProperty();
        static Automation::AutomationProperty ClassNameProperty();
        static Automation::AutomationProperty ClickablePointProperty();
        static Automation::AutomationProperty ControlTypeProperty();
        static Automation::AutomationProperty HasKeyboardFocusProperty();
        static Automation::AutomationProperty HelpTextProperty();
        static Automation::AutomationProperty IsContentElementProperty();
        static Automation::AutomationProperty IsControlElementProperty();
        static Automation::AutomationProperty IsEnabledProperty();
        static Automation::AutomationProperty IsKeyboardFocusableProperty();
        static Automation::AutomationProperty IsOffscreenProperty();
        static Automation::AutomationProperty IsPasswordProperty();
        static Automation::AutomationProperty IsRequiredForFormProperty();
        static Automation::AutomationProperty ItemStatusProperty();
        static Automation::AutomationProperty ItemTypeProperty();
        static Automation::AutomationProperty LabeledByProperty();
        static Automation::AutomationProperty LocalizedControlTypeProperty();
        static Automation::AutomationProperty NameProperty();
        static Automation::AutomationProperty OrientationProperty();
        static Automation::AutomationProperty LiveSettingProperty();
        static Automation::AutomationProperty ControlledPeersProperty();
        static Automation::AutomationProperty PositionInSetProperty();
        static Automation::AutomationProperty SizeOfSetProperty();
        static Automation::AutomationProperty LevelProperty();
        static Automation::AutomationProperty AnnotationsProperty();
        static Automation::AutomationProperty LandmarkTypeProperty();
        static Automation::AutomationProperty LocalizedLandmarkTypeProperty();
        static Automation::AutomationProperty IsPeripheralProperty();
        static Automation::AutomationProperty IsDataValidForFormProperty();
        static Automation::AutomationProperty FullDescriptionProperty();
        static Automation::AutomationProperty DescribedByProperty();
        static Automation::AutomationProperty FlowsToProperty();
        static Automation::AutomationProperty FlowsFromProperty();
        static Automation::AutomationProperty CultureProperty();
        static Automation::AutomationProperty HeadingLevelProperty();
        static Automation::AutomationProperty IsDialogProperty();
    };
}
