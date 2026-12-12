// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <minxcptypes.h>
#include <namespacealiases.h>
#include <cstdint>

#include <sal.h>
#include <winerror.h>

class CCoreServices;
class CValue;
class xstring_ptr_view;
class xstring_ptr;
namespace Parser { struct XamlBuffer; }

namespace XamlLoading
{
    _Check_return_ HRESULT LoadFromText(
        _In_ CCoreServices* pCore,
        _In_ uint32_t cXaml,
        _In_reads_(cXaml) const WCHAR* pXaml,
        _In_ bool bCreateNameScope,
        _In_ bool bRequireDefaultNamespace,
        _In_ bool bExpandTemplatesDuringParse,
        _Out_ CValue* pObject);

    _Check_return_ HRESULT LoadFromBytes(
        _In_ CCoreServices* pCore,
        _In_ const Parser::XamlBuffer& buffer,
        _In_ const xstring_ptr_view& strSourceAssemblyName,
        _In_ bool bCreateNameScope,
        _In_ bool bRequireDefaultNamespace,
        _In_ const xstring_ptr_view& strXamlResourceUri,
        _Out_ CValue *pObject);

    _Check_return_ HRESULT ConvertStringToTypedValue(
        _In_ CCoreServices* pCore,
        _In_ const xstring_ptr& strClrTypeName,
        _In_ const xstring_ptr& strText,
        _Out_ CValue* pValue);

    _Check_return_ HRESULT GetClassFullName(
        _In_ CCoreServices* pCore,
        _In_ const xstring_ptr_view& strClassName,
        _Inout_ CValue* pFullName);

    _Check_return_ HRESULT RefreshSchemaContext(
        _In_ CCoreServices* pCore);

    _Check_return_ HRESULT GenerateBinaryXaml(
        _In_                                        CCoreServices  *pCore,
        _In_reads_bytes_(cXamlTextBufferSize)            XBYTE          *pXamlTextBuffer,
        _In_                                        XUINT32         cXamlTextBufferSize,
        _Outptr_result_bytebuffer_(*pcXamlBinaryBufferSize) XBYTE         **ppXamlBinaryBuffer,
        _Out_                                       XUINT32        *pcXamlBinaryBufferSize);
}
