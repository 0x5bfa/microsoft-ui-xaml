// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "Timemgr.h"
#include "Storyboard.h"
#include "EasingFunctions.h"
#include "XamlLayoutOperations.h"

using namespace DirectUI;

namespace XamlLayout
{
_Check_return_ HRESULT SetCurrentTransitionLocation(
    _In_ CUIElement* pTarget,
    _In_ XFLOAT left,
    _In_ XFLOAT top,
    _In_ XFLOAT width,
    _In_ XFLOAT height)
{
    LayoutTransitionStorage* pStorage = NULL;
    CLayoutManager* pLayoutManager = NULL;
    IFCPTR_RETURN(pTarget);
    pLayoutManager = VisualTree::GetLayoutManagerForElement(pTarget);

    if (pTarget->HasLayoutTransitionStorage())
    {
        pStorage = pTarget->GetLayoutTransitionStorage();
        pStorage->m_currentOffset.x = pStorage->m_nextGenerationOffset.x = left;
        pStorage->m_currentOffset.y = pStorage->m_nextGenerationOffset.y = top;
        pStorage->m_currentSize.width = pStorage->m_nextGenerationSize.width = width;
        pStorage->m_currentSize.height = pStorage->m_nextGenerationSize.height= height;
        pStorage->m_nextGenerationCounter = pLayoutManager->GetNextLayoutCounter();
    }

    return S_OK;
}

_Check_return_ HRESULT SetElementEntering(
    _In_ CUIElement* pTarget,
    _In_ bool fValue)
{
    CLayoutManager* pLayoutManager = NULL;
    IFCPTR_RETURN(pTarget);

    pLayoutManager = VisualTree::GetLayoutManagerForElement(pTarget);

    if (pLayoutManager)
    {
        pTarget->m_enteredTreeCounter = fValue ? EnteredInThisTick : pLayoutManager->GetLayoutCounter() - 1;
    }

    return S_OK;
}

_Check_return_ HRESULT SetElementLeaving(
    _In_ CUIElement* pTarget,
    _In_ bool fValue)
{
    CLayoutManager* pLayoutManager = NULL;
    IFCPTR_RETURN(pTarget);

    pLayoutManager = VisualTree::GetLayoutManagerForElement(pTarget);

    if (pLayoutManager)
    {
        pTarget->m_leftTreeCounter = fValue ? LeftInThisTick : pLayoutManager->GetLayoutCounter() - 1;
    }

    return S_OK;
}

_Check_return_ HRESULT DeferContainerUnlink(
    _In_ CUIElement* pTarget
    )
{
    CUIElementCollection* pCollection = NULL;
    CUIElement* pParent = NULL;

    IFCPTR_RETURN(pTarget);
    ASSERT(pTarget->GetParentInternal()->OfTypeByIndex<KnownTypeIndex::UIElement>());
    pParent = static_cast<CUIElement*>(pTarget->GetParentInternal());

    pCollection = static_cast<CUIElementCollection*>(pParent->GetChildren());

    if (pCollection && pCollection->HasUnloadingStorage() && pCollection->m_pUnloadingStorage->ContainsKey(pTarget))
    {
        UnloadCleanup* pRemoveLogicToExecute = pCollection->m_pUnloadingStorage->Get(pTarget);
        *pRemoveLogicToExecute = (UnloadCleanup) (*pRemoveLogicToExecute | UC_UnlinkContainer);
    }
    else
    {
        IFC_RETURN(E_UNEXPECTED);
    }

    return S_OK;
}

_Check_return_ HRESULT QueryElementTransition(
    _In_ CUIElement* pTarget,
    _Out_ bool* pHasTransition,
    _Out_opt_ DirectUI::TransitionTrigger* pTransitionTrigger)
{
    LayoutTransitionStorage* pStorage = NULL;

    IFCPTR_RETURN(pHasTransition);
    IFCPTR_RETURN(pTarget);

    *pHasTransition = false;

    if (pTarget->HasLayoutTransitionStorage())
    {
        pStorage = pTarget->GetLayoutTransitionStorage();
        TransitionTrigger trigger = pStorage->GetTrigger();

        *pHasTransition = trigger != DirectUI::TransitionTrigger::NoTrigger;
        if (*pHasTransition && pTransitionTrigger)
        {
            IFC_RETURN(pStorage->GetTriggerForPublicConsumption(pTransitionTrigger));
        }
    }

    return S_OK;
}

_Check_return_ HRESULT GetTransitionLayoutTick(_In_ CUIElement* pTarget, _Out_ XINT16* pTick)
{
    CLayoutManager* pLayoutManager = NULL;
    IFCPTR_RETURN(pTarget);

    pLayoutManager = VisualTree::GetLayoutManagerForElement(pTarget);
    if (pLayoutManager)
    {
        *pTick = pLayoutManager->GetLayoutCounter();
    }

    return S_OK;
}

_Check_return_ HRESULT GetCurrentVisualState(
    _In_ CVisualStateGroup* pVisualStateGroup,
    _Out_ CValue *pCurrentState)
{
    CVisualState* pCurrentVisualState = nullptr;

    IFCEXPECT_RETURN(pVisualStateGroup);
    IFCEXPECT_RETURN(pCurrentState);

    // will addref
    IFC_RETURN(pVisualStateGroup->GetCurrentVisualState(&pCurrentVisualState));

    // A vsg does not necessarily have a current visual state
    if (pCurrentVisualState)
    {
        pCurrentState->SetObjectNoRef(pCurrentVisualState);
        pCurrentVisualState = NULL;
    }
    else
    {
        pCurrentState->SetNull();
    }

    return S_OK;
}

_Check_return_ HRESULT DestroyTransitionElement(
    _In_ CCoreServices* pCore,
    _In_opt_ CUIElement* pTargetUIElement,
    _In_opt_ CUIElement* pParentElement,
    _In_opt_ CUIElement* pTransitionElement)
{
    CTransitionRoot* layerNoRef = nullptr;

    IFCPTR_RETURN(pCore);

    if (pParentElement)
    {
        layerNoRef = pParentElement->GetLocalTransitionRoot(true);
    }
    else
    {
        // It's possible pTargetUIElement was in a XamlIslandRoot, but is no longer parented.  We'll check
        // both the pTargetUIElement and pTransitionElement to see if they were in an island.
        CXamlIslandRoot* xamlIslandRoot = VisualTree::GetXamlIslandRootForElement(pTargetUIElement);
        if (!xamlIslandRoot)
        {
            xamlIslandRoot = VisualTree::GetXamlIslandRootForElement(pTransitionElement);
        }

        if (xamlIslandRoot)
        {
            layerNoRef = xamlIslandRoot->GetTransitionRootNoRef();
        }
        else
        {
            layerNoRef = pCore->GetTransitionRootForElement(pTargetUIElement);
        }
    }
    IFCPTR_RETURN(layerNoRef);

    if (pTransitionElement)
    {
        ASSERT(pTransitionElement->OfTypeByIndex<KnownTypeIndex::LayoutTransitionElement>());

        IFC_RETURN(static_cast<CLayoutTransitionElement*>(pTransitionElement)->DetachTransition(pTargetUIElement, layerNoRef));
    }

    return S_OK;
}

_Check_return_ HRESULT CreateTransitionElement(
    _In_ CCoreServices* pCore,
    _In_ CUIElement* pTargetUIElement,
    _In_opt_ CUIElement* pParentElement,
    _In_ bool isAbsolutelyPositioned,
    _Outptr_ CUIElement** ppTransitionElement)
{
    HRESULT hr = S_OK;

    CTransitionRoot* layerNoRef = nullptr;
    CLayoutTransitionElement* pDestinationElement = nullptr;
    XPOINTF origin = {0., 0.};

    IFCPTR(pCore);
    IFCPTR(pTargetUIElement);
    IFCPTR(ppTransitionElement);

    IFC(CLayoutTransitionElement::Create(
        pTargetUIElement,
        isAbsolutelyPositioned,
        &pDestinationElement));

    pDestinationElement->SetDestinationOffset(origin);

    if (pParentElement)
    {
        layerNoRef = pParentElement->GetLocalTransitionRoot(true);
    }
    else
    {
        layerNoRef = pCore->GetTransitionRootForElement(pTargetUIElement);
    }

    IFCPTR(layerNoRef);

    IFC(pDestinationElement->AttachTransition(pTargetUIElement, layerNoRef));
    *ppTransitionElement = pDestinationElement;
    pDestinationElement = nullptr;

Cleanup:
    if (FAILED(hr))
    {
        VERIFYHR(DestroyTransitionElement(pCore, pTargetUIElement, pParentElement, pDestinationElement));
    }
    ReleaseInterface(pDestinationElement);
    RRETURN(hr);
}

_Check_return_ HRESULT SetTransitionDestinationOffset(
    _In_ CUIElement* pTransitionElement,
    _In_ XFLOAT x,
    _In_ XFLOAT y)
{
    XPOINTF offset = { x, y };

    static_cast<CLayoutTransitionElement*>(pTransitionElement)->SetDestinationOffset(offset);

    RRETURN(S_OK);
}
}
