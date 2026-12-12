// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CItemCollection;
class CItemsControl;
class CItemsPresenter;
class CUIElement;

namespace XamlItemPresentation
{
    _Check_return_ HRESULT ItemsControl_SetItemCollection(_In_ CItemCollection* nativeItemCollection, _In_ CItemsControl* nativeItemsControl);

    _Check_return_ HRESULT ItemsControl_ClearVisualChildren(_In_ CItemsControl* nativeItemsControl, _In_ bool bHostIsReplaced);

    _Check_return_ HRESULT ItemsControl_DisplayMemberPathChanged(_In_ CItemsControl* nativeItemsControl);

    _Check_return_ HRESULT ItemsControl_RecreateVisualChildren(_In_ CItemsControl* nativeItemsControl);

    _Check_return_ HRESULT ItemsControl_NotifyAllItemsAdded(_In_ CItemsControl* nativeItemsControl);

    _Check_return_ HRESULT ItemsPresenter_Dispose(_In_ CItemsPresenter* pNativeItemsPresenter);

    _Check_return_ HRESULT ExecuteDeferredUnlinkAction(_In_ CUIElement* nativeTarget);

    _Check_return_ HRESULT ValidateCommandBarElement(_In_ CDependencyObject* pObject);

    _Check_return_ HRESULT ValidateHubSection(_In_ CDependencyObject* pObject);

    _Check_return_ HRESULT ValidateMenuFlyoutItem(_In_ CDependencyObject* pObject);
}
