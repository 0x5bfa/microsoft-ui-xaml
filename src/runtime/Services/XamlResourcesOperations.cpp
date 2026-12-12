// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "XamlResourcesOperations.h"

using namespace DirectUI;

namespace XamlResources
{
_Check_return_ HRESULT CombineResourceUri(
    _In_ CCoreServices *pCore,
    _In_ const xstring_ptr_view& strBaseUri,
    _In_ const xstring_ptr_view& strUri,
    _Out_ xruntime_string_ptr* pstrCombinedUri
    )
{
    xref_ptr<IPALResourceManager> pResourceManager;
    xstring_ptr strLocalCombinedUri;

    wrl::ComPtr<IPALUri> pBaseUri;
    IFC_RETURN(gps->UriCreate(strBaseUri.GetCount(), strBaseUri.GetBuffer(), &pBaseUri));

    IFC_RETURN(pCore->GetResourceManager(pResourceManager.ReleaseAndGetAddressOf()));
    wrl::ComPtr<IPALUri> pCombinedUri;
    IFC_RETURN(pResourceManager->CombineResourceUri(pBaseUri.Get(), strUri, &pCombinedUri));
    IFC_RETURN(pCombinedUri->GetCanonical(&strLocalCombinedUri));
    IFC_RETURN(strLocalCombinedUri.Promote(pstrCombinedUri));

    return S_OK;
}

_Check_return_ HRESULT GetBaseUri(
    _In_ CCoreServices *pCore,
    _Out_ xstring_ptr* pstrBaseUri
    )
{
    IPALUri *pBaseUri = pCore->GetBaseUriNoRef();

    IFC_RETURN(pBaseUri->GetCanonical(pstrBaseUri));

    return S_OK;
}
}
