// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CDependencyObject;
class CDependencyProperty;
class CValue;

namespace XamlProperties
{
    _Check_return_ HRESULT GetObjectBaseUri(
        _In_ CDependencyObject *pObject,
        _Out_ CValue *pValue);

    _Check_return_ HRESULT GetAssociationState(
        _In_ CDependencyObject* pObject,
        _Out_ bool* pfIsAssociated,
        _Out_ bool* pfAllowsMultipleAssociations);

    _Check_return_ HRESULT GetPropertyValueFromStyle(
        _In_ bool bUseBuiltInStyle,
        _In_ CDependencyObject* pElement,
        _In_ const CDependencyProperty* pDP,
        _Out_ CValue* pValue,
        _Out_ bool* pbFoundValue);
}
