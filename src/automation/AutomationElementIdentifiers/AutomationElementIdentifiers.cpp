// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PROVIDER)
    Automation::AutomationProperty AutomationElementIdentifiers::AcceleratorKeyProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AcceleratorKeyPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AccessKeyProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AccessKeyPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AutomationIdProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AutomationIdPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::BoundingRectangleProperty()
    {
        static auto value = make<AutomationProperty>(UIA_BoundingRectanglePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ClassNameProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ClassNamePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ClickablePointProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ClickablePointPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ControlTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ControlTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HasKeyboardFocusProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HasKeyboardFocusPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HelpTextProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HelpTextPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsContentElementProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsContentElementPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsControlElementProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsControlElementPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsEnabledProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsEnabledPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsKeyboardFocusableProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsKeyboardFocusablePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsOffscreenProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsOffscreenPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsPasswordProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsPasswordPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsRequiredForFormProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsRequiredForFormPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ItemStatusProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ItemStatusPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ItemTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ItemTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LabeledByProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LabeledByPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LocalizedControlTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LocalizedControlTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::NameProperty()
    {
        static auto value = make<AutomationProperty>(UIA_NamePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::OrientationProperty()
    {
        static auto value = make<AutomationProperty>(UIA_OrientationPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LiveSettingProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LiveSettingPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::ControlledPeersProperty()
    {
        static auto value = make<AutomationProperty>(UIA_ControllerForPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::PositionInSetProperty()
    {
        static auto value = make<AutomationProperty>(UIA_PositionInSetPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::SizeOfSetProperty()
    {
        static auto value = make<AutomationProperty>(UIA_SizeOfSetPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LevelProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LevelPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::AnnotationsProperty()
    {
        static auto value = make<AutomationProperty>(UIA_AnnotationObjectsPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LandmarkTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LandmarkTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::LocalizedLandmarkTypeProperty()
    {
        static auto value = make<AutomationProperty>(UIA_LocalizedLandmarkTypePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsPeripheralProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsPeripheralPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsDataValidForFormProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsDataValidForFormPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FullDescriptionProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FullDescriptionPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::DescribedByProperty()
    {
        static auto value = make<AutomationProperty>(UIA_DescribedByPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FlowsToProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FlowsToPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::FlowsFromProperty()
    {
        static auto value = make<AutomationProperty>(UIA_FlowsFromPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::CultureProperty()
    {
        static auto value = make<AutomationProperty>(UIA_CulturePropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::HeadingLevelProperty()
    {
        static auto value = make<AutomationProperty>(UIA_HeadingLevelPropertyId);
        return value;
    }
    Automation::AutomationProperty AutomationElementIdentifiers::IsDialogProperty()
    {
        static auto value = make<AutomationProperty>(UIA_IsDialogPropertyId);
        return value;
    }
#else
#include "Automation.AutomationElementIdentifiers.factory.g.inl"
#endif
