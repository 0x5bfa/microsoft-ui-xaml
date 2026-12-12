// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "XamlVisualTreeOperations.h"

using namespace DirectUI;

namespace XamlVisualTree
{
_Check_return_ HRESULT GetVisualRelative(
    _In_ CUIElement* pElement,
    _In_ XINT32 iRelativeLinkKind,
    _Inout_ CValue* pRelative)
{
    CDependencyObject* pObjectNoRef = nullptr;

    IFCEXPECT_RETURN(pElement);

    // Get the parent or children

    if (iRelativeLinkKind == 0 /* VisualRelativeKind_Child */)
    {
        pObjectNoRef = (CDependencyObject*)pElement->GetChildren();
    }
    else if (iRelativeLinkKind == 1 /* VisualRelativeKind_Parent */)
    {
        pObjectNoRef = (CDependencyObject*)pElement->GetParent();
    }
    else // VisualRelativeKind_Root
    {
        ASSERT(iRelativeLinkKind == 2 /* VisualRelativeKind_Root */);
        pObjectNoRef = (CDependencyObject*)pElement->GetTreeRoot(true);
    }

    // If it's not NULL, return the object to the framework
    // with a ref count and with a type ID.
    if (pObjectNoRef != NULL)
    {
        pRelative->SetObjectAddRef(pObjectNoRef);
    }

    return S_OK;
}

_Check_return_ HRESULT ClearChildren(
        _In_ CUIElement* pElement )
{
    CCollection* pChildren = pElement->GetChildren();

    if( pChildren != NULL )
    {
        IFC_RETURN( pChildren->Clear() );
    }

    return S_OK;
}

_Check_return_ HRESULT TryGetContentTemplateRoot(
    _In_ CContentControl* pContentControl,
    _Outptr_ CUIElement** ppContentTemplateRoot)
{
    IFCPTR_RETURN(pContentControl);
    IFCCATASTROPHIC_RETURN(ppContentTemplateRoot);

    // this returns addreffed
    *ppContentTemplateRoot = pContentControl->GetContentTemplateRoot().detach();

    return S_OK;
}

_Check_return_ HRESULT TransformRootToVisual(
    _In_ CCoreServices* pCore,
    _In_opt_ CUIElement* pRelativeElement,
    _Outptr_ CGeneralTransform** returnValue)
{
    CUIElement *pRootVisual = NULL;

    if (pRelativeElement && pCore->HasXamlIslandRoots())
    {
        pRootVisual = do_pointer_cast<CUIElement>(pCore->GetRootForElement(pRelativeElement));
    }

    if (!pRootVisual)
    {
        IFCEXPECT_RETURN(pCore);
        pRootVisual = pCore->GetMainRootVisual();
    }

    if (pRootVisual)
    {
        xref_ptr<CGeneralTransform> transform;
        IFC_RETURN(pRootVisual->TransformToVisual(pRelativeElement, &transform));
        *returnValue = transform.detach();
    }

    return S_OK;
}

//
// List of properties that are disallowed on Page element when it has a SwapChainBackgroundPanel child.
//
static const KnownPropertyIndex INVALID_PAGE_PROPERTIES_IF_SCBP_CHILD[13] =
{
    KnownPropertyIndex::UIElement_Clip,
    KnownPropertyIndex::UIElement_Opacity,
    KnownPropertyIndex::UIElement_RenderTransform,
    KnownPropertyIndex::UIElement_Projection,
    KnownPropertyIndex::UIElement_RenderTransformOrigin,
    KnownPropertyIndex::FrameworkElement_Width,
    KnownPropertyIndex::FrameworkElement_Height,
    KnownPropertyIndex::FrameworkElement_MinWidth,
    KnownPropertyIndex::FrameworkElement_MaxWidth,
    KnownPropertyIndex::FrameworkElement_MinHeight,
    KnownPropertyIndex::FrameworkElement_MaxHeight,
    KnownPropertyIndex::FrameworkElement_Margin,
    KnownPropertyIndex::Control_Background
};

// Private helper method, checks if child of passed Page element is SwapChainBackgroundPanel.
static void Page_GetSwapChainBackgroundPanelChild(
    _In_ CUIElement *pUIElement,
    _Outptr_result_maybenull_ CSwapChainBackgroundPanel **ppSCBP)
{
    CSwapChainBackgroundPanel *pSCBP = NULL;
    CUIElement **ppChildren = NULL;
    XUINT32 childCount = 0;

    pUIElement->GetChildrenInRenderOrder(&ppChildren, &childCount);

    if (childCount > 0)
    {
        CUIElement *pChild = ppChildren[0];
        pSCBP = do_pointer_cast<CSwapChainBackgroundPanel>(pChild);

        if (pSCBP != NULL)
        {
            // SCBP can be the only child of Page element.
            ASSERT(childCount == 1);
        }
    }

    *ppSCBP = pSCBP;
}

// Private helper method, checks that passed property is not set on the Page element.
static _Check_return_ HRESULT Page_ValidatePropertyIsDefault(
    _In_ CCoreServices* pCore,
    _In_ CDependencyObject *pDO,
    KnownPropertyIndex propertyIndex)
{
    const CDependencyProperty *pdp = MetadataAPI::GetDependencyPropertyByIndex(propertyIndex);

    if (!pDO->IsPropertyDefault(pdp))
    {
        //
        // We want to disallow setting of unsupported rendering property on the Page if its content is SwapChainBackgroundPanel.
        // We don?t apply any of the Page/SCBP properties to the background DX swap chain.
        // So content would look incorrect if Page rendered any of these properties and DX swap chain still looked rectangular
        // and occupied the render target size. Ideally, we want to do this validation and throw exception before SetValue.
        // Since that requires adding SetValue validation in DXaml side, it seems OK to just clear the property if it wasn?t supported.
        //
        IFC_RETURN(pDO->ClearValue(pdp));

        IFC_RETURN(CErrorService::OriginateInvalidOperationError(pCore, AG_E_PAGE_INVALID_PROPERTY_SET_HAS_SCBP_CHILD, pdp->GetName()));
    }

    return S_OK;
}

//
// When Page child is SwapChainBackgroundPanel, this helper validates that disallowed layout properties are not set on Page.
// The reason for enforcing this restriction is - some properties cannot be correctly implemented in both
// modes of SwapChainBackgroundPanel rendering, when multiple swap chain optimization is on and off. e.g. Margin, RenderTransform.
// Also some other properties like Background do not make sense when SCBP has a background swap chain set that occupies the whole render target size.
//
_Check_return_ HRESULT ValidateSwapChainPageProperties(
    _In_ CCoreServices* pCore,
    _In_ CUIElement *pUIElement
    )
{
    CSwapChainBackgroundPanel *pSCBPNoRef = NULL;
    Page_GetSwapChainBackgroundPanelChild(pUIElement, &pSCBPNoRef);

    if (pSCBPNoRef != NULL)
    {
        for (XUINT32 i = 0; i < ARRAYSIZE(INVALID_PAGE_PROPERTIES_IF_SCBP_CHILD); i++)
        {
            IFC_RETURN(Page_ValidatePropertyIsDefault(
                pCore,
                pUIElement,
                INVALID_PAGE_PROPERTIES_IF_SCBP_CHILD[i]));
        }
    }

    return S_OK;
}

//
// Enforces same check as ValidateSwapChainPageProperties(), except for just passed property index.
//
_Check_return_ HRESULT ValidateSwapChainPageProperty(
    _In_ CCoreServices* pCore,
    _In_ CUIElement *pUIElement,
    KnownPropertyIndex propertyIndex)
{
    CSwapChainBackgroundPanel *pSCBPNoRef = NULL;
    Page_GetSwapChainBackgroundPanelChild(pUIElement, &pSCBPNoRef);

    if (pSCBPNoRef != NULL)
    {
        // Check if this is one of the blocked properties.

        bool isBlockedProperty = false;

        for (XUINT32 i = 0; i < ARRAYSIZE(INVALID_PAGE_PROPERTIES_IF_SCBP_CHILD); i++)
        {
            if (propertyIndex == INVALID_PAGE_PROPERTIES_IF_SCBP_CHILD[i])
            {
                isBlockedProperty = true;
                break;
            }
        }

        if (isBlockedProperty)
        {
            IFC_RETURN(Page_ValidatePropertyIsDefault(pCore, pUIElement, propertyIndex));
        }
    }

    return S_OK;
}

//
// Ensures Page element is a root visual if its content is a SwapChainBackgroundPanel element.
//
_Check_return_ HRESULT ValidateSwapChainPageRoot(
    _In_ CCoreServices* pCore,
    _In_ CUIElement *pUIElement
    )
{
    CSwapChainBackgroundPanel *pSCBPNoRef = NULL;
    Page_GetSwapChainBackgroundPanelChild(pUIElement, &pSCBPNoRef);

    if (pSCBPNoRef != NULL)
    {
        CUIElement *pRoot = static_cast<CUIElement*>(pCore->getVisualRoot());
        if (pRoot != pUIElement)
        {
            IFC_RETURN(CErrorService::OriginateInvalidOperationError(pCore, AG_E_PAGE_MUST_BE_ROOT_WHEN_SCBP_CHILD));
        }
    }

    return S_OK;
}
}
