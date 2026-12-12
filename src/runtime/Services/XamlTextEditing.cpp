// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"
#include "XamlTextEditing.h"
#include <Hyperlink.g.h>
#include <MenuFlyoutItem.g.h>
#include <CaretBrowsingDialog.h>

using namespace DirectUI;
using namespace DirectUISynonyms;

namespace XamlTextEditing
{
    _Check_return_ HRESULT AddProofingMenuItemHandler(_In_ CDependencyObject* pMenuFlyoutItem, _In_ INTERNAL_EVENT_HANDLER eventHandler)
    {
        return DirectUI::MenuFlyoutItem::AddProofingItemHandlerStatic(pMenuFlyoutItem, eventHandler);
    }

    _Check_return_ HRESULT Hyperlink_OnClick(
        _In_ CDependencyObject* nativeHost
        )
    {
        HRESULT hr = S_OK;
        DependencyObject *pDO = nullptr;
        IHyperlink *pHyperlink = nullptr;
        Hyperlink *pHyperlinkPrivate = nullptr;

        IFC(DirectUI::DependencyObject::GetRuntimeInterface(nativeHost, &pDO));
        IFC(ctl::do_query_interface(pHyperlink, pDO));
        pHyperlinkPrivate = static_cast<Hyperlink*>(pHyperlink);

        IFC(pHyperlinkPrivate->OnClick());

    Cleanup:
        ReleaseInterface(pHyperlink);
        ctl::release_interface(pDO);
        return hr;
    }

    void PopCaretBrowsingDialog(_In_ IInspectable* xamlRoot)
    {
        DirectUI::PopCaretBrowsingContentDialog(xamlRoot);
    }
}
