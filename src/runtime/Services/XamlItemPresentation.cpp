// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlItemPresentation.h"
#include <ItemContainerGenerator.g.h>
#include <CommandBarElementCollection.g.h>
#include <HubSectionCollection.g.h>
#include <MenuFlyoutItemBaseCollection.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlItemPresentation
{
    _Check_return_ HRESULT ExecuteDeferredUnlinkAction(_In_ CUIElement* nativeTarget)
    {
        return DirectUI::ItemContainerGenerator::ExecuteDeferredUnlinkAction(nativeTarget);
    }

    _Check_return_ HRESULT ValidateCommandBarElement(_In_ CDependencyObject* pObject)
    {
        return DirectUI::CommandBarElementCollection::ValidateItem(pObject);
    }

    _Check_return_ HRESULT ValidateHubSection(_In_ CDependencyObject* pObject)
    {
        return DirectUI::HubSectionCollection::ValidateItem(pObject);
    }

    _Check_return_ HRESULT ValidateMenuFlyoutItem(_In_ CDependencyObject* pObject)
    {
        return DirectUI::MenuFlyoutItemBaseCollection::ValidateItem(pObject);
    }
}
