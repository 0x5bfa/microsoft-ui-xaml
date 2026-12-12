// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlAppBars.h"
#include <UserControl.g.h>
#include <IApplicationBarService.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlAppBars
{
    _Check_return_ HRESULT Register(_In_ CDependencyObject* nativeDO)
    {
        return DirectUI::UserControl::RegisterAppBarsCallback(nativeDO);
    }

    _Check_return_ HRESULT Unregister(_In_ CDependencyObject* nativeDO)
    {
        return DirectUI::UserControl::UnregisterAppBarsCallback(nativeDO);
    }

    _Check_return_ HRESULT GetStatus(_In_ CDependencyObject* object, _Out_ bool* pbIsOpenTop, _Out_ bool* pbIsStickyTop, _Out_ XFLOAT* pWidthTop, _Out_ XFLOAT* pHeightTop, _Out_ bool* pbIsOpenBottom, _Out_ bool* pbIsStickyBottom, _Out_ XFLOAT* pWidthBottom, _Out_ XFLOAT* pHeightBottom)
    {
        return DirectUI::ApplicationBarServiceStatics::GetAppBarStatus(object, pbIsOpenTop, pbIsStickyTop, pWidthTop, pHeightTop, pbIsOpenBottom, pbIsStickyBottom, pWidthBottom, pHeightBottom);
    }

    _Check_return_ HRESULT ToggleOnMouseRightTapped(_In_ IInspectable* xamlRootInspectable)
    {
        return DirectUI::ApplicationBarServiceStatics::ProcessToggleApplicationBarsFromMouseRightTapped(xamlRootInspectable);
    }
}
