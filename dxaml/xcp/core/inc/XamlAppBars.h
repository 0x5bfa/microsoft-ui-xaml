// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <sal.h>
#include <winerror.h>

class CDependencyObject;
struct IInspectable;

namespace XamlAppBars
{
    _Check_return_ HRESULT Register(_In_ CDependencyObject* nativeDO);

    _Check_return_ HRESULT Unregister(_In_ CDependencyObject* nativeDO);

    _Check_return_ HRESULT GetStatus(_In_ CDependencyObject* object, _Out_ bool* pbIsOpenTop, _Out_ bool* pbIsStickyTop, _Out_ XFLOAT* pWidthTop, _Out_ XFLOAT* pHeightTop, _Out_ bool* pbIsOpenBottom, _Out_ bool* pbIsStickyBottom, _Out_ XFLOAT* pWidthBottom, _Out_ XFLOAT* pHeightBottom);

    _Check_return_ HRESULT ToggleOnMouseRightTapped(_In_ IInspectable* xamlRootInspectable);
}
