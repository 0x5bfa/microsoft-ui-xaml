// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlItemPresentation.h"
#include <ItemsControl.g.h>
#include <ItemsPresenter.g.h>
#include <ItemContainerGenerator.g.h>
#include <CommandBarElementCollection.g.h>
#include <HubSectionCollection.g.h>
#include <MenuFlyoutItemBaseCollection.g.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlItemPresentation
{
    _Check_return_ HRESULT ItemsControl_SetItemCollection(_In_ CItemCollection* nativeItemCollection, _In_ CItemsControl* nativeItemsControl)
    {
        return DirectUI::ItemsControl::SetItemCollectionStatic(nativeItemCollection, nativeItemsControl);
    }

    _Check_return_ HRESULT ItemsControl_ClearVisualChildren(_In_ CItemsControl* nativeItemsControl, _In_ bool bHostIsReplaced)
    {
        return DirectUI::ItemsControl::ClearVisualChildren(nativeItemsControl, bHostIsReplaced);
    }

    _Check_return_ HRESULT ItemsControl_DisplayMemberPathChanged(_In_ CItemsControl* nativeItemsControl)
    {
        return DirectUI::ItemsControl::DisplayMemberPathChanged(nativeItemsControl);
    }

    _Check_return_ HRESULT ItemsControl_RecreateVisualChildren(_In_ CItemsControl* nativeItemsControl)
    {
        return DirectUI::ItemsControl::RecreateVisualChildren(nativeItemsControl);
    }

    _Check_return_ HRESULT ItemsControl_NotifyAllItemsAdded(_In_ CItemsControl* nativeItemsControl)
    {
        return DirectUI::ItemsControl::NotifyAllItemsAdded(nativeItemsControl);
    }

    _Check_return_ HRESULT ItemsPresenter_Dispose(_In_ CItemsPresenter* pNativeItemsPresenter)
    {
        return DirectUI::ItemsPresenter::Dispose(pNativeItemsPresenter);
    }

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
