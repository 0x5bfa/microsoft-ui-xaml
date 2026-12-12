// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CCoreServices;
class xruntime_string_ptr;
class xstring_ptr_view;
class xstring_ptr;

namespace XamlResources
{
    _Check_return_ HRESULT CombineResourceUri(
        _In_ CCoreServices *pCore,
        _In_ const xstring_ptr_view& strBaseUri,
        _In_ const xstring_ptr_view& strUri,
        _Out_ xruntime_string_ptr* pstrCombinedUri);

    _Check_return_ HRESULT GetBaseUri(
        _In_ CCoreServices *pCore,
        _Out_ xstring_ptr* pstrBaseUri);
}
