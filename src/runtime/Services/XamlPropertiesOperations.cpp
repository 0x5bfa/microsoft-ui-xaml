// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "XamlPropertiesOperations.h"

using namespace DirectUI;

extern "C"
void
CDECL
TESTSignalManagedMemLeak(_Out_ bool *showAssert)
{
#if DEBUG
    GetPALDebuggingServices()->TESTSignalManagedMemLeak(showAssert);
#else
    *showAssert = false;
#endif
}

namespace XamlProperties
{
_Check_return_ HRESULT GetAssociationState(
    _In_ CDependencyObject* pObject,
    _Out_ bool* pfIsAssociated,
    _Out_ bool* pfAllowsMultipleAssociations)
{
    IFCEXPECT_RETURN(pObject);
    IFCEXPECT_RETURN(pfIsAssociated);
    IFCEXPECT_RETURN(pfAllowsMultipleAssociations);

    *pfIsAssociated = (pObject->IsAssociated() != 0);
    *pfAllowsMultipleAssociations = (pObject->DoesAllowMultipleAssociation() != 0);

    return S_OK;
}

_Check_return_ HRESULT GetObjectBaseUri(
    _In_ CDependencyObject *pObject,
    _Out_ CValue *pValue
    )
{
    xstring_ptr strUri;

    wrl::ComPtr<IPALUri> pUri;
    pUri.Attach(pObject->GetBaseUri());
    if (!pUri)
    {
        pValue->SetNull();
        return S_OK;
    }

    IFC_RETURN(pUri->GetCanonical(&strUri));
    pValue->SetString(std::move(strUri));

    return S_OK;
}

_Check_return_ HRESULT GetPropertyValueFromStyle(
    _In_ bool bUseBuiltInStyle,
    _In_ CDependencyObject* pElement,
    _In_ const CDependencyProperty* pDP,
    _Out_ CValue* pValue,
    _Out_ bool* pbFoundValue)
{
    CFrameworkElement* pFrameworkElement = nullptr;
    CControl* pControl = nullptr;
    bool foundValue = false;

    IFCEXPECT_RETURN(pElement);
    IFCEXPECT_RETURN(pDP);

    if (bUseBuiltInStyle)
    {
        IFC_RETURN(DoPointerCast(pControl, pElement));

        IFC_RETURN(pControl->GetValueFromBuiltInStyle(
            pDP,
            pValue,
            &foundValue));
    }
    else
    {
        IFC_RETURN(DoPointerCast(pFrameworkElement, pElement));

        IFC_RETURN(pFrameworkElement->GetValueFromStyle(
            pDP,
            pValue,
            &foundValue));
    }

    *pbFoundValue = foundValue;

    return S_OK;
}
}
