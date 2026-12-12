// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minwindef.h>
#include <sal.h>
#include <winerror.h>
#include <winstring.h>

class CDependencyObject;
class CDependencyProperty;
class CFrameworkElement;
class CValue;
struct IInspectable;
class xstring_ptr;
enum class KnownPropertyIndex : UINT16;
enum class KnownTypeIndex : UINT16;

namespace XamlPropertyProjection
{
    _Check_return_ HRESULT SetTemplateBinding(_In_ CDependencyObject* source, _In_ const CDependencyProperty* sourceProperty, _In_ CDependencyObject* target, _In_ const CDependencyProperty* targetProperty);

    _Check_return_ HRESULT GetCustomTypeIndex(_In_ CDependencyObject* target, _Out_ KnownTypeIndex* typeID);

    _Check_return_ HRESULT GetCustomTypeFullName(_In_ CDependencyObject* target, _Out_ xstring_ptr* pstrFullName);

    _Check_return_ HRESULT HaveSameType(_In_ CDependencyObject* nativeObject1, _In_ CDependencyObject* nativeObject2, _Out_ bool* areEqual);

    _Check_return_ HRESULT SetDataContext(_In_ CFrameworkElement* pElement, _In_ CValue* pValue);

    _Check_return_ HRESULT ClearDataContext(_In_ CFrameworkElement* pElement);

    _Check_return_ HRESULT ExternalObjectReference_GetTarget(_In_ CDependencyObject* pDO, _Outptr_opt_result_maybenull_ IInspectable** ppTarget);

    _Check_return_ HRESULT SetBinding(_In_ CDependencyObject* source, _In_ HSTRING path, _In_ CDependencyObject* target, KnownPropertyIndex targetPropertyIndex);
}
