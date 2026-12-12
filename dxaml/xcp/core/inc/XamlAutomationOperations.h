// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CCoreServices;
class CDependencyObject;
class CTextAdapter;
class CTextRangeAdapter;
class CValue;
namespace UIAXcp { enum APAutomationEvents; }

namespace XamlAutomation
{
    _Check_return_ HRESULT GetTextProviderValue(
        _In_ CTextAdapter* ptextprovider,
        _In_ XUINT32 nAPIIndex,
        _In_ CValue pArg,
        _Out_ CValue* pData);

    _Check_return_ HRESULT GetTextRangeProviderValue(
        _In_ CTextRangeAdapter* ptextprovider,
        _In_ XUINT32 nAPIIndex,
        _In_ CValue pArg,
        _Out_ CValue* pData);

    _Check_return_ HRESULT GetTextRangeArray(
        _In_ CTextAdapter* pTextProvider,
        _In_ XUINT32 nAPIIndex,
        _Outptr_result_buffer_all_(*pnCount) CTextRangeAdapter*** pppChildren,
        _Out_ XINT32* pnCount);

    _Check_return_ HRESULT HasListener(
        _In_ CCoreServices* pCore,
        _In_ UIAXcp::APAutomationEvents nAutomationEventIndex,
        _Out_ bool* bExists);

    _Check_return_ HRESULT RaiseFocusChangedOnWindow(
        _In_ CCoreServices* pCore,
        _In_ CDependencyObject* sender);
}
