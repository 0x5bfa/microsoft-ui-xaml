// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "XamlAutomationOperations.h"

using namespace DirectUI;

namespace XamlAutomation
{
_Check_return_ HRESULT GetTextProviderValue(
    _In_ CTextAdapter* pTextProvider,              // comes in as a CDependencyObject interface
    _In_ XUINT32 nAPIIndex,
    _In_ CValue arg,
    _Out_ CValue* pData)
{
    UIAXcp::SupportedTextSelection selectionType;
    CDependencyObject *pArgObject = NULL;
    XPOINTF* pPoint = NULL;

    pData->Unset();

    xref_ptr<CTextRangeAdapter> pTextRangeProviderOut;
    switch (nAPIIndex)
    {
    case 0:
        IFC_RETURN(pTextProvider->GetDocumentRange(pTextRangeProviderOut.ReleaseAndGetAddressOf()));
        if (pTextRangeProviderOut)
        {
            pData->SetObjectNoRef(pTextRangeProviderOut.detach());
        }
        else
        {
            pData->SetNull();
        }
        break;
    case 1:
        IFC_RETURN(pTextProvider->GetSupportedTextSelection(&selectionType));
        pData->SetEnum(selectionType);
        break;
    case 4:
        pData->SetNull();
        if (arg.GetType() == valueObject)
        {
            IFC_RETURN(arg.GetObject(pArgObject));
            IFC_RETURN(pTextProvider->RangeFromChild(static_cast<CAutomationPeer*>(pArgObject), pTextRangeProviderOut.ReleaseAndGetAddressOf()));
            if (pTextRangeProviderOut)
            {
                pData->SetObjectNoRef(pTextRangeProviderOut.detach());
            }
        }
        break;
    case 5:
        pData->SetNull();
        if(arg.GetType() ==  valuePoint)
        {
            IFC_RETURN(arg.GetPoint(pPoint));
            IFC_RETURN(pTextProvider->RangeFromPoint(*pPoint, pTextRangeProviderOut.ReleaseAndGetAddressOf()));
            if (pTextRangeProviderOut)
            {
                pData->SetObjectNoRef(pTextRangeProviderOut.detach());
            }
        }
        break;
    default:
        ASSERT(false, "Invalid call for an API in GetTextProviderValue");
        break;
    }

    return S_OK;
}

_Check_return_ HRESULT GetTextRangeArray(
    _In_ CTextAdapter* pTextProvider,
    _In_ XUINT32 nAPIIndex,
    _Outptr_result_buffer_all_(*pnCount) CTextRangeAdapter*** pppChildren,
    _Out_ XINT32* pnCount)
{
    *pppChildren = NULL;
    *pnCount = 0;

    switch (nAPIIndex)
    {
    case 2:
        IFC_RETURN(pTextProvider->GetSelection(pppChildren, pnCount));
        break;
    case 3:
        IFC_RETURN(pTextProvider->GetVisibleRanges(pppChildren, pnCount));
        break;
    default:
        ASSERT(false, "Invalid call for an API in GetTextRangeArray");
        break;
    }

    return S_OK;
}

_Check_return_ HRESULT GetTextRangeProviderValue(
    _In_ CTextRangeAdapter* pTextRangeProvider,              // comes in as a CDependencyObject interface
    _In_ XUINT32 nAPIIndex,
    _In_ CValue arg,
    _Out_ CValue* pData)
{
    CDependencyObject *pArgObject = NULL;
    CTextRangeAdapter *pTextRangeProviderIn = NULL;
    UIAXcp::TextUnit unit;
    XUINT32 argIntVal;
    bool bReturnVal = false;
    CAutomationPeer *pAPOut = NULL;

    pData->Unset();

    xref_ptr<CTextRangeAdapter> pTextRangeProviderOut;
    switch (nAPIIndex)
    {
    case 0: //Clone
        IFC_RETURN(pTextRangeProvider->Clone(pTextRangeProviderOut.ReleaseAndGetAddressOf()));
        if (pTextRangeProviderOut)
        {
            pData->SetObjectNoRef(pTextRangeProviderOut.detach());
        }
        else
        {
            pData->SetNull();
        }
        break;
    case 1: //Compare
        if (arg.GetType() == valueObject)
        {
            IFC_RETURN(arg.GetObject(pArgObject));
            pTextRangeProviderIn = do_pointer_cast<CTextRangeAdapter>(pArgObject);
            IFC_RETURN(pTextRangeProvider->Compare(pTextRangeProviderIn, &bReturnVal));
            pData->SetBool(!!bReturnVal);
            break;
        }
    case 3: //ExpandEnclosingUnit
        if(arg.IsEnum())
        {
            IFC_RETURN(arg.GetEnum(argIntVal));
            unit = (UIAXcp::TextUnit)argIntVal;
            IFC_RETURN(pTextRangeProvider->ExpandToEnclosingUnit(unit));
        }
        break;
    case 6: //GetAttributeValue
        if(arg.GetType() ==  valueSigned)
        {
            IFC_RETURN(pTextRangeProvider->GetAttributeValue(static_cast<DirectUI::AutomationTextAttributesEnum>(arg.AsSigned()), pData));
        }
        break;
    case 8:
        IFC_RETURN(pTextRangeProvider->GetEnclosingElement(&pAPOut));
        if (pAPOut)
        {
            pData->SetObjectAddRef(pAPOut);
        }
        else
        {
            pData->SetNull();
        }
        break;
    case 9:
        if (arg.GetType() == valueSigned)
        {
            xstring_ptr strString;
            IFC_RETURN(pTextRangeProvider->GetText(arg.AsSigned(), &strString));
            pData->SetString(std::move(strString));
        }
        break;
    case 13:
        IFC_RETURN(pTextRangeProvider->Select());
        break;
    case 14:
        IFC_RETURN(pTextRangeProvider->AddToSelection());
        break;
    case 15:
        IFC_RETURN(pTextRangeProvider->RemoveFromSelection());
        break;
    case 16:
        IFC_RETURN(pTextRangeProvider->ScrollIntoView());
        break;
    default:
        ASSERT(false, "Invalid call for an API in GetTextRangeProviderValue");
        break;
    }

    return S_OK;
}

_Check_return_ HRESULT HasListener(
    _In_ CCoreServices* pCore,
    _In_ UIAXcp::APAutomationEvents nAutomationEventIndex,
    _Out_ bool* bExists)
{
    if (!pCore || !bExists)
    {
        IFC_RETURN(E_INVALIDARG);
    }

    *bExists = pCore->UIAClientsAreListening(nAutomationEventIndex) == S_OK;

    return S_OK;
}

_Check_return_ HRESULT RaiseFocusChangedOnWindow(
    _In_ CCoreServices* pCore,
    _In_ CDependencyObject* sender)
{
    if (!pCore)
    {
        IFC_RETURN(E_INVALIDARG);
    }

    IFC_RETURN(pCore->UIARaiseFocusChangedEventOnUIAWindow(sender));

    return S_OK;
}
}
