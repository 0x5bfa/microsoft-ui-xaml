// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "NodeStreamCache.h"
#include <CColor.h>
#include <XamlSchemaContext.h>
#include <XamlBinaryMetadata.h>
#include <XbfWriter.h>
#include <XbfVersioning.h>
#include "XamlLoadingOperations.h"

using namespace DirectUI;

namespace XamlLoading
{
_Check_return_ HRESULT LoadFromText(
    _In_ CCoreServices* pCore,
    _In_ uint32_t cXaml,
    _In_reads_ (cXaml) const WCHAR* pXaml,
    _In_ bool bCreateNameScope,
    _In_ bool bRequireDefaultNamespace,
    _In_ bool bExpandTemplatesDuringParse,
    _Out_ CValue* pObject)
{
    CDependencyObject *pDO_out = nullptr;

    IFCEXPECT_RETURN(pCore);

    IFC_RETURN(pCore->GetBrowserHost()->CreateFromXaml(cXaml, pXaml, bCreateNameScope, bRequireDefaultNamespace, bExpandTemplatesDuringParse, &pDO_out));
    pObject->SetObjectNoRef(static_cast<CDependencyObject*>(pDO_out));

    return S_OK;
}

_Check_return_ HRESULT LoadFromBytes(
    _In_ CCoreServices* pCore,
    _In_ const Parser::XamlBuffer& buffer,
    _In_ const xstring_ptr_view& strSourceAssemblyName,
    _In_ bool bCreateNameScope,
    _In_ bool bRequireDefaultNamespace,
    _In_ const xstring_ptr_view& strXamlResourceUri,
    _Out_ CValue *pObject)
{
    CDependencyObject *pDO_out = nullptr;

    IFCEXPECT_RETURN(pCore);

    IFC_RETURN(pCore->ParseXaml(
        buffer,
        false /*bForceUtf16*/,
        bCreateNameScope,
        bRequireDefaultNamespace,
        &pDO_out,
        strSourceAssemblyName,
        false /*bExpandTemplatesDuringParse*/,
        strXamlResourceUri));

    pObject->SetObjectNoRef(pDO_out);

    return S_OK;
}

_Check_return_ HRESULT ConvertStringToTypedValue(
    _In_ CCoreServices* pCore,
    _In_ const xstring_ptr& strClrTypeName,
    _In_ const xstring_ptr& strText,
    _Out_ CValue* pValue)
{
    XStringBuilder coreTypeNameBuilder;
    CREATEPARAMETERS cp(pCore);

    IFC_RETURN(coreTypeNameBuilder.Initialize());

    // Tags of the form '?Name' in the known types table are type converters. Try that first.
    IFC_RETURN(coreTypeNameBuilder.AppendChar(L'?'));
    IFC_RETURN(coreTypeNameBuilder.Append(strClrTypeName));

    const CClassInfo* pClassInfo = DirectUI::MetadataAPI::GetBuiltinClassInfoByName(
        XSTRING_PTR_EPHEMERAL_FROM_BUILDER(coreTypeNameBuilder));

    // Tags of the form '.Name' in the known types table are abstract base classes.
    // Some of the abstract classes support creation from string. Try that next.
    if (pClassInfo == nullptr)
    {
        coreTypeNameBuilder.GetMutableBuffer()[0] = L'.';

        pClassInfo = DirectUI::MetadataAPI::GetBuiltinClassInfoByName(
            XSTRING_PTR_EPHEMERAL_FROM_BUILDER(coreTypeNameBuilder));
    }

    // Finally, look up all other object types.
    if (pClassInfo == nullptr)
    {
        pClassInfo = DirectUI::MetadataAPI::GetBuiltinClassInfoByName(strClrTypeName);
    }

    if (pClassInfo == nullptr)
    {
        IFC_RETURN(static_cast<HRESULT>(CLR_E_PARSER_BAD_TYPE));
    }

    // There is a subtle historical difference between a 0-length string
    // and "nothing/default" when calling Create methods, so we only
    // set the string value in non-null cases.
    if (strText.GetCount() > 0)
    {
        cp.m_value.SetString(strText);
    }

    const CREATEPFN pfnCreate = pClassInfo->GetCoreConstructor();

    // If there is no core constructor, then return E_NOTIMPL, caller will handle this error.
    if (pfnCreate == nullptr)
    {
        IFC_NOTRACE_RETURN(E_NOTIMPL);
    }

    xref_ptr<CDependencyObject> pDO;
    IFC_RETURN(pfnCreate(pDO.ReleaseAndGetAddressOf(), &cp));

    // Convert DO to CValue
    CValue* val = pValue;

    switch (pDO->GetTypeIndex())
    {
    case KnownTypeIndex::Int32:
        {
            CInt32 *cInt32 = static_cast<CInt32 *>(pDO.get());
            val->SetSigned(cInt32->m_iValue);
        }
        break;
    case KnownTypeIndex::Double:
        {
            CDouble *cDouble = static_cast<CDouble *>(pDO.get());
            val->SetFloat(cDouble->m_eValue);
        }
        break;
    case KnownTypeIndex::String:
        {
            CString *cString = static_cast<CString *>(pDO.get());
            if (cString->m_strString.IsNull())
            {
                IFC_RETURN(E_FAIL);
            }

            val->SetString(cString->m_strString);
        }
        break;
    case KnownTypeIndex::Point:
        {
            CPoint *cPoint = static_cast<CPoint *>(pDO.get());

            XPOINTF *pXf = new XPOINTF;

            *pXf = cPoint->m_pt;
            val->SetPoint(pXf);
        }
        break;
    case KnownTypeIndex::Rect:
        {
            CRect *cRect = static_cast<CRect *>(pDO.get());

            XRECTF* pXf = new XRECTF;

            *pXf = cRect->m_rc;
            val->SetRect(pXf);
        }
        break;
    case KnownTypeIndex::Color:
        {
            CColor *cColor = static_cast<CColor *>(pDO.get());
            val->SetColor(cColor->m_rgb);
        }
        break;
    case KnownTypeIndex::Thickness:
        {
            CThickness *cThickness = static_cast<CThickness *>(pDO.get());

            XTHICKNESS *pXf = new XTHICKNESS;

            *pXf = cThickness->m_thickness;
            val->SetThickness(pXf);
        }
        break;

    case KnownTypeIndex::GridLength:
        {
            CGridLength *pGridLength = static_cast<CGridLength *>(pDO.get());

            XGRIDLENGTH *pXf = new XGRIDLENGTH;

            *pXf = pGridLength->m_gridLength;
            val->SetGridLength(pXf);
        }
        break;

    default:
        // Note that Boolean types are created as Enumerated internally, so we don't need a separate case for INDEX_BOOLEAN here.
        if (pDO->GetClassInformation()->IsEnum())
        {
            CEnumerated *cEnum = static_cast<CEnumerated *>(pDO.get());
            if (pDO->GetClassInformation()->IsCompactEnum())
            {
                ASSERT(cEnum->m_nValue <= UINT8_MAX);
                val->SetEnum8(static_cast<uint8_t>(cEnum->m_nValue));
            }
            else
            {
                val->SetEnum(cEnum->m_nValue);
            }
        }
        else
        {
            // We want to disable UIElement derived types as custom properties.
            if (pDO->OfTypeByIndex<KnownTypeIndex::UIElement>())
            {
                IFC_RETURN(E_FAIL);
            }
            else
            {
                val->SetObjectNoRef(pDO.detach());
            }
        }
    }

    return S_OK;
}

_Check_return_ HRESULT GetClassFullName(
    _In_ CCoreServices* pCore,
    _In_ const xstring_ptr_view& strClassName,
    _Inout_ CValue* pFullName)
{
    xstring_ptr strFullName;

    IFCEXPECT_RETURN(pCore);

    IFC_RETURN(pCore->GetFullClassName(strClassName, &strFullName));

    pFullName->SetString(strFullName);

    return S_OK;
}

_Check_return_ HRESULT RefreshSchemaContext(
    _In_ CCoreServices* pCore)
{
    IFCEXPECT_RETURN(pCore);

    IFC_RETURN(pCore->RefreshXamlSchemaContext());

    return S_OK;
}

_Check_return_ HRESULT GenerateBinaryXaml(
    _In_                                        CCoreServices  *pCore,
    _In_reads_bytes_(cXamlTextBufferSize)            XBYTE          *pXamlTextBuffer,
    _In_                                        XUINT32         cXamlTextBufferSize,
    _Outptr_result_bytebuffer_(*pcXamlBinaryBufferSize) XBYTE         **ppXamlBinaryBuffer,
    _Out_                                       XUINT32        *pcXamlBinaryBufferSize
    )
{
    HRESULT hr = S_OK;
    std::shared_ptr<XbfWriter> spXbfWriter;

    pCore->SetIsGeneratingBinaryXaml(true);

    spXbfWriter = std::make_shared<XbfWriter>(pCore, Parser::Versioning::OSVersions::WINBLUE);
    IFC(spXbfWriter->ProcessXamlTextBuffer(pXamlTextBuffer, cXamlTextBufferSize, ppXamlBinaryBuffer, pcXamlBinaryBufferSize));

Cleanup:
    pCore->SetIsGeneratingBinaryXaml(false);
    RRETURN(hr);
}
}
