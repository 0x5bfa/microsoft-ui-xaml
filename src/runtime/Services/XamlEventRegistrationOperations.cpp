// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "precomp.h"

#include "xcpsafe.h"
#include "MetadataAPI.h"
#include "Timemgr.h"
#include "Storyboard.h"
#include "EasingFunctions.h"
#include "XamlEventRegistrationOperations.h"

using namespace DirectUI;

namespace XamlEventRegistration
{
_Check_return_ HRESULT SetElementEventInterest(
    _In_ CDependencyObject* hElement,
    _In_ DirectUI::ManagedEvent nManagedEventIndex,
    _In_ bool bWantsToHandleEvent)
{
    CUIElement* pUIElement = do_pointer_cast<CUIElement>(hElement);

    switch (nManagedEventIndex)
    {
        case DirectUI::ManagedEvent::ManagedEventSizeChanged:
            IFCPTR_RETURN(pUIElement);
            pUIElement->SetWantsSizeChanged(bWantsToHandleEvent);
            break;

        case DirectUI::ManagedEvent::ManagedEventLayoutUpdated:
            {
                IFCPTR_RETURN(pUIElement);
                CLayoutManager* pLayoutManager = VisualTree::GetLayoutManagerForElement(pUIElement);

                if (pLayoutManager)
                {
                    (bWantsToHandleEvent) ?
                        pLayoutManager->IncreaseLayoutUpdatedSubscriberCounter() :
                        pLayoutManager->DecreaseLayoutUpdatedSubscriberCounter();
                }
            }
            break;

        case DirectUI::ManagedEvent::ManagedEventInheritanceContextChanged:
            hElement->SetWantsInheritanceContextChanged(bWantsToHandleEvent);
            break;
    }

    return S_OK;
}

_Check_return_ HRESULT SetStaticEventInterest(
    _In_ CCoreServices* pCore,
    _In_ DirectUI::ManagedEvent nManagedEventIndex,
    _In_ bool bWantsToHandleEvent)
{
    IFCEXPECT_RETURN(pCore);

    switch (nManagedEventIndex)
    {
    case DirectUI::ManagedEvent::ManagedEventRendering:
        IFC_RETURN(pCore->SetWantsRendering(bWantsToHandleEvent));
        break;
    case DirectUI::ManagedEvent::ManagedEventRendered:
        pCore->SetWantsCompositionTargetRenderedEvent(bWantsToHandleEvent);
        break;
    default:
        IFC_RETURN(E_UNEXPECTED);
    }

    return S_OK;
}
}
